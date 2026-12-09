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

    EchoOnStreams::EchoOnStreams(services::MethodSerializerFactory& serializerFactory, const EchoErrorPolicy& errorPolicy)
        : serializerFactory{ serializerFactory }
        , errorPolicy{ errorPolicy }
    {}

    EchoOnStreams::~EchoOnStreams()
    {
        Reset();
    }

    void EchoOnStreams::Reset()
    {
        requireInitialization = true;
        countingSentWriter.OnAllocatable(infra::emptyFunction);
        ResetReading();
        really_assert(countingSentWriter.Allocatable());
        countingSentWriter.OnAllocatable([this]()
            {
                StreamWriterDone();
            });

        while (!sendRequesters.empty())
            sendRequesters.front().CancelRequestSend();

        if (sendingProxy != nullptr)
            sendingProxy->CancelRequestSend();

        sendingProxy = nullptr;
        methodSerializer = nullptr;
        partlySent = false;
        skipNextStream = false;
        delayDataReceived = false;
        delayedDataReceived = false;
    }

    void EchoOnStreams::SetPolicy(EchoPolicy& policy)
    {
        this->policy = &policy;
    }

    void EchoOnStreams::RequestSend(ServiceProxy& serviceProxy)
    {
        policy->RequestSend(serviceProxy, [this](services::ServiceProxy& proxy)
            {
                assert(!sendRequesters.has_element(proxy));
                sendRequesters.push_back(proxy);

                TryGrantSend();
            });
    }

    void EchoOnStreams::ServiceDone()
    {
        ReleaseDeserializer();

        if (readerPtr != nullptr)
            DataReceivedInReader();
    }

    void EchoOnStreams::CancelRequestSend(ServiceProxy& serviceProxy)
    {
        if (sendRequesters.has_element(serviceProxy))
            sendRequesters.erase(serviceProxy);
        else if (&serviceProxy == sendingProxy)
        {
            sendingProxy = nullptr;
            skipNextStream = true;
        }
        else if (policy->PendingRequestSend(serviceProxy))
            policy->CancelRequestSend(serviceProxy);
        else
            LOG_AND_ABORT("CancelRequestSend with no pending request");
    }

    services::MethodSerializerFactory& EchoOnStreams::SerializerFactory()
    {
        return serializerFactory;
    }

    void EchoOnStreams::DataReceived(infra::SharedPtr<infra::StreamReaderWithRewinding>&& reader)
    {
        really_assert(!requireInitialization);
        really_assert(readerPtr == nullptr);
        readerPtr = std::move(reader);
        bufferedReader.emplace(receiveBuffer, *readerPtr);

        if (!delayDataReceived)
            DataReceivedInReader();
        else
            delayedDataReceived = true;
    }

    void EchoOnStreams::ReleaseReader()
    {
        // Ensure that the destruction of bufferedReader does not result in overflowing receiveBuffer
        while (readerPtr != nullptr && !readerPtr->Empty())
            readerPtr->ExtractContiguousRange(std::numeric_limits<std::size_t>::max());

        limitedReaderAccess.SetAction(infra::emptyFunction);
        bufferedReader.reset();
        readerPtr = nullptr;
    }

    void EchoOnStreams::Initialized()
    {
        if (partlySent)
        {
            sendingProxy = nullptr;
            methodSerializer = nullptr;
            skipNextStream = true;
        }

        ResetReading();
        // ResetReading() can leave unread data in receiveBuffer
        receiveBuffer.clear();
        ReleaseDeserializer();

        if (limitedReaderAccess.Referenced())
            DiscardReferencedLimitedReader();
        else
            limitedReader.reset();

        requireInitialization = false;
    }

    void EchoOnStreams::DiscardReferencedLimitedReader()
    {
        // limitedReader is still referenced, so it is destroyed when released; its input is destroyed already, so until then it gives no data
        limitedReader->ResetLength(0);
        limitedReader->SwitchInput(emptyReader);
        limitedReaderAccess.SetAction([this]()
            {
                limitedReader.reset();
                DataReceivedInReader();
            });
    }

    void EchoOnStreams::ReleaseDeserializer()
    {
        methodDeserializer = nullptr;
    }

    void EchoOnStreams::ResetReading()
    {
        ReleaseReader();
    }

    void EchoOnStreams::TryGrantSend()
    {
        if (!skipNextStream && sendingProxy == nullptr && !sendRequesters.empty())
        {
            sendingProxy = &sendRequesters.front();
            sendingProxySize = sendingProxy->CurrentRequestedSize()                              // payload
                               + 2 * infra::MaxVarIntSize(std::numeric_limits<uint64_t>::max()); // echo framing overhead (service and method id)

            sendRequesters.pop_front();
            RequestSendStream(sendingProxySize);
        }
    }

    infra::SharedPtr<MethodSerializer> EchoOnStreams::GrantSend(ServiceProxy& proxy)
    {
        return proxy.GrantSend();
    }

    infra::SharedPtr<MethodDeserializer> EchoOnStreams::StartingMethod(uint32_t serviceId, uint32_t methodId, infra::SharedPtr<MethodDeserializer>&& deserializer)
    {
        return std::move(deserializer);
    }

    void EchoOnStreams::SendStreamAvailable(infra::SharedPtr<infra::StreamWriter>&& writer)
    {
        if (skipNextStream)
        {
            skipNextStream = false;
            TryGrantSend();
        }
        else
        {
            if (methodSerializer == nullptr)
            {
                methodSerializer = GrantSend(*sendingProxy);
                policy->GrantingSend(*sendingProxy);
            }

            really_assert(countingSentWriter.Allocatable());
            auto countingSentWriterPtr = countingSentWriter.Emplace(std::move(writer), sendingProxySize);
            partlySent = methodSerializer->Serialize(infra::MakeContainedSharedObject(*countingSentWriterPtr->writer, countingSentWriterPtr));
        }
    }

    void EchoOnStreams::StreamWriterDone()
    {
        if (partlySent)
            RequestSendStream(sendingProxySize);
        else
        {
            sendingProxy = nullptr;
            methodSerializer = nullptr;
            TryGrantSend();
        }
    }

    void EchoOnStreams::DataReceivedInReader()
    {
        if (limitedReader != std::nullopt && readerPtr != nullptr && !limitedReaderAccess.Referenced())
            ContinueReceiveMessage();

        while (readerPtr != nullptr && methodDeserializer == nullptr && !limitedReaderAccess.Referenced())
        {
            if (limitedReader == std::nullopt)
                StartReceiveMessage();

            if (limitedReader != std::nullopt && readerPtr != nullptr)
                ContinueReceiveMessage();
        }

        if (readerPtr != nullptr && readerPtr->Empty() && !limitedReaderAccess.Referenced())
        {
            bufferedReader.reset();
            readerPtr = nullptr;
        }
    }

    void EchoOnStreams::StartReceiveMessage()
    {
        auto start = bufferedReader->ConstructSaveMarker();
        infra::DataInputStream::WithErrorPolicy stream(*bufferedReader, infra::softFail);
        infra::StreamErrorPolicy formatErrorPolicy(infra::softFail);
        infra::ProtoParser parser(stream, formatErrorPolicy);
        auto serviceId = static_cast<uint32_t>(parser.GetVarInt());
        auto [contents, methodId] = parser.GetPartialField();

        if (stream.Failed())
        {
            // bufferedReader is rewound to the start, so that the remainder of the reader is buffered. When readerPtr is set to nullptr,
            // any data present in reader is not repeated the next time
            bufferedReader->Rewind(start);
            bufferedReader.reset();
            readerPtr = nullptr;
        }
        else if (formatErrorPolicy.Failed() || !std::holds_alternative<infra::PartialProtoLengthDelimited>(contents))
            errorPolicy.MessageFormatError("Format failed or contents not PartialProtoLengthDelimited");
        else
        {
            limitedReader.emplace(*bufferedReader, std::get<infra::PartialProtoLengthDelimited>(contents).length);
            StartMethod(serviceId, methodId, std::get<infra::PartialProtoLengthDelimited>(contents).length);

            if (formatErrorPolicy.Failed())
                errorPolicy.MessageFormatError("Format failed");
        }
    }

    void EchoOnStreams::MethodContents(infra::SharedPtr<infra::StreamReaderWithRewinding>&& reader)
    {
        methodDeserializer->MethodContents(std::move(reader));
    }

    void EchoOnStreams::ContinueReceiveMessage()
    {
        limitedReader->SwitchInput(*bufferedReader);
        limitedReaderAccess.SetAction(infra::emptyFunction);
        MethodContents(limitedReaderAccess.MakeShared(*limitedReader));

        if (limitedReaderAccess.Referenced())
            limitedReaderAccess.SetAction([this]()
                {
                    auto& self = *this;
                    LimitedReaderDone();
                    // LimitedReaderDone() may result in limitedReaderAccess' completion callback being reset, which invalidates the saved this pointer
                    self.DataReceivedInReader();
                });
        else
            LimitedReaderDone();
    }

    void EchoOnStreams::StartMethod(uint32_t serviceId, uint32_t methodId, uint32_t size)
    {
        if (!NotifyObservers([this, serviceId, methodId, size](auto& service)
                {
                    if (service.AcceptsService(serviceId))
                    {
                        methodDeserializer = StartingMethod(serviceId, methodId, service.StartMethod(serviceId, methodId, size, errorPolicy));
                        return true;
                    }

                    return false;
                }))
        {
            errorPolicy.ServiceNotFound(serviceId);
            methodDeserializer = StartingMethod(serviceId, methodId, deserializerDummy.Emplace(*this));
        }
    }

    void EchoOnStreams::LimitedReaderDone()
    {
        delayDataReceived = true;
        if (bufferedReader->Empty())
            ReleaseReader();

        if (limitedReader->LimitReached())
        {
            limitedReader.reset();
            if (methodDeserializer->Failed())
            {
                errorPolicy.MessageFormatError("Deserializer failed");
                ReleaseDeserializer();
            }
            else
                methodDeserializer->ExecuteMethod();
        }

        delayDataReceived = false;
        if (delayedDataReceived)
        {
            delayedDataReceived = false;
            DataReceivedInReader();
        }
    }
}
