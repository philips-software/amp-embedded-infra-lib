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

    EchoOnStreams::ChannelState::ChannelState(EchoOnStreams& owner, EchoChannel channel)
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
        , redChannel(*this, EchoChannel::red)
        , blueChannel(*this, EchoChannel::blue)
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
        auto& channelState = StateForChannel(serviceProxy.Channel());
        policy->RequestSend(serviceProxy, [this, &channelState](services::ServiceProxy& proxy)
            {
                assert(!channelState.sendRequesters.has_element(proxy));
                channelState.sendRequesters.push_back(proxy);

                TryGrantSend(channelState);
            });
    }

    void EchoOnStreams::ServiceDone(EchoChannel channel)
    {
        auto& channelState = StateForChannel(channel);
        if (channelState.methodDeserializer != nullptr)
            ReleaseDeserializer(channelState.channel);

        if (channelState.readerPtr != nullptr)
            DataReceivedInReader(channelState);
    }

    void EchoOnStreams::CancelRequestSend(ServiceProxy& serviceProxy)
    {
        auto& channelState = StateForChannel(serviceProxy.Channel());
        if (channelState.sendRequesters.has_element(serviceProxy))
            channelState.sendRequesters.erase(serviceProxy);
        else if (&serviceProxy == channelState.sendingProxy)
        {
            channelState.sendingProxy = nullptr;
            channelState.skipNextStream = true;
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
        redChannel.countingSentWriter.OnAllocatable(infra::emptyFunction);
        blueChannel.countingSentWriter.OnAllocatable(infra::emptyFunction);
        ResetReading();
        really_assert(redChannel.countingSentWriter.Allocatable());
        really_assert(blueChannel.countingSentWriter.Allocatable());
        redChannel.countingSentWriter.OnAllocatable([this]()
            {
                StreamWriterDone(redChannel);
            });
        blueChannel.countingSentWriter.OnAllocatable([this]()
            {
                StreamWriterDone(blueChannel);
            });

        ResetChannel(redChannel);
        ResetChannel(blueChannel);
    }

    void EchoOnStreams::ResetChannel(ChannelState& channelState)
    {
        while (!channelState.sendRequesters.empty())
            channelState.sendRequesters.front().CancelRequestSend();

        if (channelState.sendingProxy != nullptr)
            channelState.sendingProxy->CancelRequestSend();

        channelState.sendingProxy = nullptr;
        channelState.methodSerializer = nullptr;
        channelState.partlySent = false;
        channelState.skipNextStream = false;
        channelState.delayDataReceived = false;
        channelState.delayedDataReceived = false;
        channelState.limitedReader.reset();
        if (channelState.methodDeserializer != nullptr)
            ReleaseDeserializer(channelState.channel);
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
        auto& channelState = StateForChannel(channel);
        if (channelState.skipNextStream)
        {
            channelState.skipNextStream = false;
            TryGrantSend(channelState);
        }
        else
        {
            if (channelState.methodSerializer == nullptr)
            {
                channelState.methodSerializer = GrantSend(*channelState.sendingProxy);
                policy->GrantingSend(*channelState.sendingProxy);
            }

            really_assert(channelState.countingSentWriter.Allocatable());
            auto countingSentWriter = channelState.countingSentWriter.Emplace(std::move(writer), channelState.sendingProxySize);
            channelState.partlySent = channelState.methodSerializer->Serialize(infra::MakeContainedSharedObject(*countingSentWriter->writer, countingSentWriter));
        }
    }

    void EchoOnStreams::StreamWriterDone(ChannelState& channelState)
    {
        if (channelState.partlySent)
            RequestSendStream(channelState.sendingProxySize, channelState.channel);
        else
        {
            channelState.sendingProxy = nullptr;
            channelState.methodSerializer = nullptr;
            TryGrantSend(channelState);
        }
    }

    void EchoOnStreams::DataReceived(infra::SharedPtr<infra::StreamReaderWithRewinding>&& reader, EchoChannel channel)
    {
        auto& channelState = StateForChannel(channel);
        really_assert(channelState.readerPtr == nullptr);
        channelState.readerPtr = std::move(reader);
        channelState.bufferedReader.emplace(channelState.receiveBuffer, *channelState.readerPtr);

        if (!channelState.delayDataReceived)
            DataReceivedInReader(channelState);
        else
            channelState.delayedDataReceived = true;
    }

    void EchoOnStreams::ReleaseReader(ChannelState& channelState)
    {
        while (channelState.readerPtr != nullptr && !channelState.readerPtr->Empty())
            channelState.readerPtr->ExtractContiguousRange(std::numeric_limits<std::size_t>::max());

        channelState.limitedReaderAccess.SetAction(infra::emptyFunction);
        channelState.bufferedReader.reset();
        channelState.readerPtr = nullptr;
    }

    void EchoOnStreams::Initialized()
    {
        for (auto channel : { EchoChannel::red, EchoChannel::blue })
            InitializedChannel(StateForChannel(channel));
    }

    void EchoOnStreams::InitializedChannel(ChannelState& channelState)
    {
        if (channelState.partlySent)
        {
            channelState.sendingProxy = nullptr;
            channelState.methodSerializer = nullptr;
            channelState.skipNextStream = true;
        }

        ReleaseReader(channelState);
        channelState.limitedReader.reset();
        if (channelState.methodDeserializer != nullptr)
            ReleaseDeserializer(channelState.channel);
    }

    void EchoOnStreams::ReleaseDeserializer(EchoChannel channel)
    {
        StateForChannel(channel).methodDeserializer = nullptr;
    }

    void EchoOnStreams::ResetReading()
    {
        ReleaseReader(redChannel);
        ReleaseReader(blueChannel);
    }

    void EchoOnStreams::MethodContents(EchoChannel channel, infra::SharedPtr<infra::StreamReaderWithRewinding>&& reader)
    {
        StateForChannel(channel).methodDeserializer->MethodContents(std::move(reader));
    }

    EchoOnStreams::ChannelState& EchoOnStreams::StateForChannel(EchoChannel channel)
    {
        if (independentChannels && channel == EchoChannel::blue)
            return blueChannel;
        return redChannel;
    }

    const EchoOnStreams::ChannelState& EchoOnStreams::StateForChannel(EchoChannel channel) const
    {
        if (independentChannels && channel == EchoChannel::blue)
            return blueChannel;
        return redChannel;
    }

    void EchoOnStreams::TryGrantSend(ChannelState& channelState)
    {
        if (!channelState.skipNextStream && channelState.sendingProxy == nullptr && !channelState.sendRequesters.empty())
        {
            channelState.sendingProxy = &channelState.sendRequesters.front();
            channelState.sendingProxySize = channelState.sendingProxy->CurrentRequestedSize() + 2 * infra::MaxVarIntSize(std::numeric_limits<uint64_t>::max());

            channelState.sendRequesters.pop_front();
            RequestSendStream(channelState.sendingProxySize, channelState.channel);
        }
    }

    void EchoOnStreams::DataReceivedInReader(ChannelState& channelState)
    {
        if (channelState.limitedReader != std::nullopt && channelState.readerPtr != nullptr)
            ContinueReceiveMessage(channelState);

        while (channelState.readerPtr != nullptr && channelState.methodDeserializer == nullptr && !channelState.limitedReaderAccess.Referenced())
        {
            if (channelState.limitedReader == std::nullopt)
                StartReceiveMessage(channelState);

            if (channelState.limitedReader != std::nullopt && channelState.readerPtr != nullptr)
                ContinueReceiveMessage(channelState);
        }

        if (channelState.readerPtr != nullptr && channelState.readerPtr->Empty() && !channelState.limitedReaderAccess.Referenced())
        {
            channelState.bufferedReader.reset();
            channelState.readerPtr = nullptr;
        }
    }

    void EchoOnStreams::StartReceiveMessage(ChannelState& channelState)
    {
        auto start = channelState.bufferedReader->ConstructSaveMarker();
        infra::DataInputStream::WithErrorPolicy stream(*channelState.bufferedReader, infra::softFail);
        infra::StreamErrorPolicy formatErrorPolicy(infra::softFail);
        infra::ProtoParser parser(stream, formatErrorPolicy);
        auto serviceId = static_cast<uint32_t>(parser.GetVarInt());
        auto [contents, methodId] = parser.GetPartialField();

        if (stream.Failed())
        {
            channelState.bufferedReader->Rewind(start);
            channelState.bufferedReader.reset();
            channelState.readerPtr = nullptr;
        }
        else if (formatErrorPolicy.Failed() || !std::holds_alternative<infra::PartialProtoLengthDelimited>(contents))
            errorPolicy.MessageFormatError("Format failed or contents not PartialProtoLengthDelimited");
        else
        {
            channelState.limitedReader.emplace(*channelState.bufferedReader, std::get<infra::PartialProtoLengthDelimited>(contents).length);
            StartMethod(channelState, serviceId, methodId, std::get<infra::PartialProtoLengthDelimited>(contents).length);

            if (formatErrorPolicy.Failed())
                errorPolicy.MessageFormatError("Format failed");
        }
    }

    void EchoOnStreams::ContinueReceiveMessage(ChannelState& channelState)
    {
        channelState.limitedReader->SwitchInput(*channelState.bufferedReader);
        channelState.limitedReaderAccess.SetAction(infra::emptyFunction);
        MethodContents(channelState.channel, channelState.limitedReaderAccess.MakeShared(*channelState.limitedReader));

        if (channelState.limitedReaderAccess.Referenced())
        {
            auto* channelStatePtr = &channelState;
            channelState.limitedReaderAccess.SetAction([this, channelStatePtr]()
                {
                    auto* owner = this;
                    auto* currentChannelState = channelStatePtr;
                    owner->LimitedReaderDone(*currentChannelState);
                    owner->DataReceivedInReader(*currentChannelState);
                });
        }
        else
            LimitedReaderDone(channelState);
    }

    void EchoOnStreams::StartMethod(ChannelState& channelState, uint32_t serviceId, uint32_t methodId, uint32_t size)
    {
        bool configuredOnOtherChannel = false;
        if (!NotifyObservers([this, &channelState, serviceId, methodId, size, &configuredOnOtherChannel](auto& service)
                {
                    if (!service.AcceptsService(serviceId))
                        return false;

                    if (independentChannels && service.Channel() != channelState.channel)
                        configuredOnOtherChannel = true;
                    else
                        channelState.methodDeserializer = StartingMethod(channelState.channel, serviceId, methodId, service.StartMethod(serviceId, methodId, size, errorPolicy));
                    return true;
                }))
        {
            errorPolicy.ServiceNotFound(serviceId);
            channelState.methodDeserializer = StartingMethod(channelState.channel, serviceId, methodId, SerializerFactory(channelState.channel).MakeDummyDeserializer(*this, channelState.channel));
        }
        else if (configuredOnOtherChannel)
            channelState.methodDeserializer = StartingMethod(channelState.channel, serviceId, methodId, SerializerFactory(channelState.channel).MakeDummyDeserializer(*this, channelState.channel));
    }

    void EchoOnStreams::LimitedReaderDone(ChannelState& channelState)
    {
        channelState.delayDataReceived = true;
        if (channelState.bufferedReader->Empty())
            ReleaseReader(channelState);

        if (channelState.limitedReader->LimitReached())
        {
            channelState.limitedReader.reset();
            if (channelState.methodDeserializer->Failed())
            {
                errorPolicy.MessageFormatError("Deserializer failed");
                ReleaseDeserializer(channelState.channel);
            }
            else
                channelState.methodDeserializer->ExecuteMethod();
        }

        channelState.delayDataReceived = false;
        if (channelState.delayedDataReceived)
        {
            channelState.delayedDataReceived = false;
            DataReceivedInReader(channelState);
        }
    }
}
