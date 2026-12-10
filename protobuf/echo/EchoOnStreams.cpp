#include "protobuf/echo/EchoOnStreams.hpp"
#include "infra/stream/InputStream.hpp"
#include "infra/stream/OutputStream.hpp"
#include "infra/stream/StreamErrorPolicy.hpp"
#include "infra/syntax/ProtoFormatter.hpp"
#include "infra/syntax/ProtoParser.hpp"
#include "infra/util/Function.hpp"
#include "infra/util/ReallyAssert.hpp"
#include "infra/util/SharedPtr.hpp"
#include "protobuf/echo/Echo.hpp"
#include "protobuf/echo/EchoErrorPolicy.hpp"
#include "protobuf/echo/Serialization.hpp"
#include <cassert>
#include <cstdint>
#include <limits>
#include <optional>
#include <utility>
#include <variant>

namespace services
{
    EchoPolicy EchoOnStreams::defaultPolicy;

    EchoOnStreams::Lane::Lane(EchoOnStreams& owner, EchoChannel channel)
        : owner(owner)
        , channel(channel)
        , countingSentWriter([this]()
              {
                  this->owner.StreamWriterDone(*this);
              })
    {}

    EchoOnStreams::EchoOnStreams(services::MethodSerializerFactory& serializerFactory, const EchoErrorPolicy& errorPolicy)
        : EchoOnStreams(serializerFactory, serializerFactory, echoChannelRoutingAllRed, errorPolicy)
    {
        independentChannels = false;
    }

    EchoOnStreams::EchoOnStreams(services::MethodSerializerFactory& redSerializerFactory, services::MethodSerializerFactory& blueSerializerFactory, const EchoChannelRouting& routing, const EchoErrorPolicy& errorPolicy)
        : redSerializerFactory(redSerializerFactory)
        , blueSerializerFactory(blueSerializerFactory)
        , independentChannels(true)
        , routing(routing)
        , errorPolicy(errorPolicy)
        , redLane(*this, EchoChannel::red)
        , blueLane(*this, EchoChannel::blue)
    {}

    EchoOnStreams::~EchoOnStreams()
    {
        Reset();
    }

    void EchoOnStreams::SetPolicy(EchoPolicy& policy)
    {
        this->policy = &policy;
    }

    void EchoOnStreams::RequestSend(ServiceProxy& serviceProxy)
    {
        auto& lane = LaneFor(serviceProxy.Channel());
        policy->RequestSend(serviceProxy, [this, &lane](services::ServiceProxy& proxy)
            {
                assert(!lane.sendRequesters.has_element(proxy));
                lane.sendRequesters.push_back(proxy);

                TryGrantSend(lane);
            });
    }

    void EchoOnStreams::ServiceDone(EchoChannel channel)
    {
        auto& lane = LaneFor(channel);
        if (lane.methodDeserializer != nullptr)
            ReleaseDeserializer(lane.channel);

        if (lane.readerPtr != nullptr)
            DataReceivedInReader(lane);
    }

    void EchoOnStreams::CancelRequestSend(ServiceProxy& serviceProxy)
    {
        auto& lane = LaneFor(serviceProxy.Channel());
        if (lane.sendRequesters.has_element(serviceProxy))
            lane.sendRequesters.erase(serviceProxy);
        else if (&serviceProxy == lane.sendingProxy)
        {
            lane.sendingProxy = nullptr;
            lane.skipNextStream = true;
        }
        else if (policy->PendingRequestSend(serviceProxy))
            policy->CancelRequestSend(serviceProxy);
        else
            LOG_AND_ABORT("CancelRequestSend with no pending request");
    }

    services::MethodSerializerFactory& EchoOnStreams::SerializerFactory(EchoChannel channel)
    {
        if (independentChannels && channel == EchoChannel::blue)
            return blueSerializerFactory;
        return redSerializerFactory;
    }

    EchoChannel EchoOnStreams::ChannelForService(uint32_t serviceId) const
    {
        return routing.ChannelForService(serviceId);
    }

    void EchoOnStreams::Reset()
    {
        redLane.countingSentWriter.OnAllocatable(infra::emptyFunction);
        blueLane.countingSentWriter.OnAllocatable(infra::emptyFunction);
        ResetReading();
        really_assert(redLane.countingSentWriter.Allocatable());
        really_assert(blueLane.countingSentWriter.Allocatable());
        redLane.countingSentWriter.OnAllocatable([this]()
            {
                StreamWriterDone(redLane);
            });
        blueLane.countingSentWriter.OnAllocatable([this]()
            {
                StreamWriterDone(blueLane);
            });

        ResetLane(redLane);
        ResetLane(blueLane);
    }

    void EchoOnStreams::ResetLane(Lane& lane)
    {
        while (!lane.sendRequesters.empty())
            lane.sendRequesters.front().CancelRequestSend();

        if (lane.sendingProxy != nullptr)
            lane.sendingProxy->CancelRequestSend();

        lane.sendingProxy = nullptr;
        lane.methodSerializer = nullptr;
        lane.partlySent = false;
        lane.skipNextStream = false;
        lane.delayDataReceived = false;
        lane.delayedDataReceived = false;
        lane.limitedReader.reset();
        if (lane.methodDeserializer != nullptr)
            ReleaseDeserializer(lane.channel);
    }

    infra::SharedPtr<MethodSerializer> EchoOnStreams::GrantSend(ServiceProxy& proxy)
    {
        return proxy.GrantSend();
    }

    infra::SharedPtr<MethodDeserializer> EchoOnStreams::StartingMethod([[maybe_unused]] EchoChannel channel, [[maybe_unused]] uint32_t serviceId, [[maybe_unused]] uint32_t methodId, infra::SharedPtr<MethodDeserializer>&& deserializer)
    {
        return std::move(deserializer);
    }

    void EchoOnStreams::SendStreamAvailable(infra::SharedPtr<infra::StreamWriter>&& writer, EchoChannel channel)
    {
        auto& lane = LaneFor(channel);
        if (lane.skipNextStream)
        {
            lane.skipNextStream = false;
            TryGrantSend(lane);
        }
        else
        {
            if (lane.methodSerializer == nullptr)
            {
                lane.methodSerializer = GrantSend(*lane.sendingProxy);
                policy->GrantingSend(*lane.sendingProxy);
            }

            really_assert(lane.countingSentWriter.Allocatable());
            auto countingSentWriter = lane.countingSentWriter.Emplace(std::move(writer), lane.sendingProxySize);
            lane.partlySent = lane.methodSerializer->Serialize(infra::MakeContainedSharedObject(*countingSentWriter->writer, countingSentWriter));
        }
    }

    void EchoOnStreams::StreamWriterDone(Lane& lane)
    {
        if (lane.partlySent)
            RequestSendStream(lane.sendingProxySize, lane.channel);
        else
        {
            lane.sendingProxy = nullptr;
            lane.methodSerializer = nullptr;
            TryGrantSend(lane);
        }
    }

    void EchoOnStreams::DataReceived(infra::SharedPtr<infra::StreamReaderWithRewinding>&& reader, EchoChannel channel)
    {
        auto& lane = LaneFor(channel);
        really_assert(lane.readerPtr == nullptr);
        lane.readerPtr = std::move(reader);
        lane.bufferedReader.emplace(lane.receiveBuffer, *lane.readerPtr);

        if (!lane.delayDataReceived)
            DataReceivedInReader(lane);
        else
            lane.delayedDataReceived = true;
    }

    void EchoOnStreams::ReleaseReader(Lane& lane)
    {
        while (lane.readerPtr != nullptr && !lane.readerPtr->Empty())
            lane.readerPtr->ExtractContiguousRange(std::numeric_limits<std::size_t>::max());

        lane.limitedReaderAccess.SetAction(infra::emptyFunction);
        lane.bufferedReader.reset();
        lane.readerPtr = nullptr;
    }

    void EchoOnStreams::Initialized()
    {
        for (auto channel : { EchoChannel::red, EchoChannel::blue })
            InitializedLane(LaneFor(channel));
    }

    void EchoOnStreams::InitializedLane(Lane& lane)
    {
        if (lane.partlySent)
        {
            lane.sendingProxy = nullptr;
            lane.methodSerializer = nullptr;
            lane.skipNextStream = true;
        }

        ReleaseReader(lane);
        lane.limitedReader.reset();
        if (lane.methodDeserializer != nullptr)
            ReleaseDeserializer(lane.channel);
    }

    void EchoOnStreams::ReleaseDeserializer(EchoChannel channel)
    {
        LaneFor(channel).methodDeserializer = nullptr;
    }

    void EchoOnStreams::ResetReading()
    {
        ReleaseReader(redLane);
        ReleaseReader(blueLane);
    }

    void EchoOnStreams::MethodContents(EchoChannel channel, infra::SharedPtr<infra::StreamReaderWithRewinding>&& reader)
    {
        LaneFor(channel).methodDeserializer->MethodContents(std::move(reader));
    }

    EchoOnStreams::Lane& EchoOnStreams::LaneFor(EchoChannel channel)
    {
        if (independentChannels && channel == EchoChannel::blue)
            return blueLane;
        return redLane;
    }

    const EchoOnStreams::Lane& EchoOnStreams::LaneFor(EchoChannel channel) const
    {
        if (independentChannels && channel == EchoChannel::blue)
            return blueLane;
        return redLane;
    }

    void EchoOnStreams::TryGrantSend(Lane& lane)
    {
        if (!lane.skipNextStream && lane.sendingProxy == nullptr && !lane.sendRequesters.empty())
        {
            lane.sendingProxy = &lane.sendRequesters.front();
            lane.sendingProxySize = lane.sendingProxy->CurrentRequestedSize() + 2 * infra::MaxVarIntSize(std::numeric_limits<uint64_t>::max());

            lane.sendRequesters.pop_front();
            RequestSendStream(lane.sendingProxySize, lane.channel);
        }
    }

    void EchoOnStreams::DataReceivedInReader(Lane& lane)
    {
        if (lane.limitedReader != std::nullopt && lane.readerPtr != nullptr)
            ContinueReceiveMessage(lane);

        while (lane.readerPtr != nullptr && lane.methodDeserializer == nullptr && !lane.limitedReaderAccess.Referenced())
        {
            if (lane.limitedReader == std::nullopt)
                StartReceiveMessage(lane);

            if (lane.limitedReader != std::nullopt && lane.readerPtr != nullptr)
                ContinueReceiveMessage(lane);
        }

        if (lane.readerPtr != nullptr && lane.readerPtr->Empty() && !lane.limitedReaderAccess.Referenced())
        {
            lane.bufferedReader.reset();
            lane.readerPtr = nullptr;
        }
    }

    void EchoOnStreams::StartReceiveMessage(Lane& lane)
    {
        auto start = lane.bufferedReader->ConstructSaveMarker();
        infra::DataInputStream::WithErrorPolicy stream(*lane.bufferedReader, infra::softFail);
        infra::StreamErrorPolicy formatErrorPolicy(infra::softFail);
        infra::ProtoParser parser(stream, formatErrorPolicy);
        auto serviceId = static_cast<uint32_t>(parser.GetVarInt());
        auto [contents, methodId] = parser.GetPartialField();

        if (stream.Failed())
        {
            lane.bufferedReader->Rewind(start);
            lane.bufferedReader.reset();
            lane.readerPtr = nullptr;
        }
        else if (formatErrorPolicy.Failed() || !std::holds_alternative<infra::PartialProtoLengthDelimited>(contents))
            errorPolicy.MessageFormatError("Format failed or contents not PartialProtoLengthDelimited");
        else
        {
            lane.limitedReader.emplace(*lane.bufferedReader, std::get<infra::PartialProtoLengthDelimited>(contents).length);
            StartMethod(lane, serviceId, methodId, std::get<infra::PartialProtoLengthDelimited>(contents).length);

            if (formatErrorPolicy.Failed())
                errorPolicy.MessageFormatError("Format failed");
        }
    }

    void EchoOnStreams::ContinueReceiveMessage(Lane& lane)
    {
        lane.limitedReader->SwitchInput(*lane.bufferedReader);
        lane.limitedReaderAccess.SetAction(infra::emptyFunction);
        MethodContents(lane.channel, lane.limitedReaderAccess.MakeShared(*lane.limitedReader));

        if (lane.limitedReaderAccess.Referenced())
        {
            auto* lanePtr = &lane;
            lane.limitedReaderAccess.SetAction([this, lanePtr]()
                {
                    auto* owner = this;
                    auto* currentLane = lanePtr;
                    owner->LimitedReaderDone(*currentLane);
                    owner->DataReceivedInReader(*currentLane);
                });
        }
        else
            LimitedReaderDone(lane);
    }

    void EchoOnStreams::StartMethod(Lane& lane, uint32_t serviceId, uint32_t methodId, uint32_t size)
    {
        bool configuredOnOtherChannel = false;
        if (!NotifyObservers([this, &lane, serviceId, methodId, size, &configuredOnOtherChannel](auto& service)
                {
                    if (!service.AcceptsService(serviceId))
                        return false;

                    if (independentChannels && service.Channel() != lane.channel)
                        configuredOnOtherChannel = true;
                    else
                        lane.methodDeserializer = StartingMethod(lane.channel, serviceId, methodId, service.StartMethod(serviceId, methodId, size, errorPolicy));
                    return true;
                }))
        {
            errorPolicy.ServiceNotFound(serviceId);
            lane.methodDeserializer = StartingMethod(lane.channel, serviceId, methodId, SerializerFactory(lane.channel).MakeDummyDeserializer(*this, lane.channel));
        }
        else if (configuredOnOtherChannel)
            lane.methodDeserializer = StartingMethod(lane.channel, serviceId, methodId, SerializerFactory(lane.channel).MakeDummyDeserializer(*this, lane.channel));
    }

    void EchoOnStreams::LimitedReaderDone(Lane& lane)
    {
        lane.delayDataReceived = true;
        if (lane.bufferedReader->Empty())
            ReleaseReader(lane);

        if (lane.limitedReader->LimitReached())
        {
            lane.limitedReader.reset();
            if (lane.methodDeserializer->Failed())
            {
                errorPolicy.MessageFormatError("Deserializer failed");
                ReleaseDeserializer(lane.channel);
            }
            else
                lane.methodDeserializer->ExecuteMethod();
        }

        lane.delayDataReceived = false;
        if (lane.delayedDataReceived)
        {
            lane.delayedDataReceived = false;
            DataReceivedInReader(lane);
        }
    }
}
