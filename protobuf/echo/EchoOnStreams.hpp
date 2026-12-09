#ifndef PROTOBUF_ECHO_ON_STREAMS_HPP
#define PROTOBUF_ECHO_ON_STREAMS_HPP

#include "infra/stream/BufferingStreamReader.hpp"
#include "infra/stream/ByteInputStream.hpp"
#include "infra/stream/InputStream.hpp"
#include "infra/stream/LimitedInputStream.hpp"
#include "infra/stream/OutputStream.hpp"
#include "infra/util/BoundedDeque.hpp"
#include "infra/util/IntrusiveList.hpp"
#include "infra/util/SharedOptional.hpp"
#include "infra/util/SharedPtr.hpp"
#include "protobuf/echo/Echo.hpp"
#include "protobuf/echo/EchoErrorPolicy.hpp"
#include "protobuf/echo/Serialization.hpp"
#include <cstddef>
#include <cstdint>
#include <optional>

namespace services
{
    class EchoOnStreams
        : public Echo
    {
    public:
        explicit EchoOnStreams(services::MethodSerializerFactory& serializerFactory, const EchoErrorPolicy& errorPolicy = echoErrorPolicyAbortOnMessageFormatError);
        ~EchoOnStreams();

        // Implementation of Echo
        void SetPolicy(EchoPolicy& policy) override;
        void RequestSend(ServiceProxy& serviceProxy) override;
        void ServiceDone() override;
        void CancelRequestSend(ServiceProxy& serviceProxy) override;
        services::MethodSerializerFactory& SerializerFactory() override;

    protected:
        // Reception after Reset() requires Initialized() first.
        virtual void Reset();
        virtual infra::SharedPtr<MethodSerializer> GrantSend(ServiceProxy& proxy);
        virtual infra::SharedPtr<MethodDeserializer> StartingMethod(uint32_t serviceId, uint32_t methodId, infra::SharedPtr<MethodDeserializer>&& deserializer);
        virtual void RequestSendStream(std::size_t size) = 0;

        void SendStreamAvailable(infra::SharedPtr<infra::StreamWriter>&& writer);
        void DataReceived(infra::SharedPtr<infra::StreamReaderWithRewinding>&& reader);
        void ReleaseReader();
        void Initialized();
        virtual void MethodContents(infra::SharedPtr<infra::StreamReaderWithRewinding>&& reader);
        virtual void ReleaseDeserializer();
        virtual void ResetReading();

    private:
        void TryGrantSend();

        void StreamWriterDone();
        void DataReceivedInReader();
        void StartReceiveMessage();
        void ContinueReceiveMessage();
        void StartMethod(uint32_t serviceId, uint32_t methodId, uint32_t size);
        void LimitedReaderDone();
        void DiscardReferencedLimitedReader();

    private:
        struct CountingSentWriter
        {
            CountingSentWriter(infra::SharedPtr<infra::StreamWriter>&& writer, std::size_t& size)
                : writer(std::move(writer))
                , size(size)
            {
                size -= this->writer->Available();
            }

            CountingSentWriter(const CountingSentWriter& other) = delete;
            CountingSentWriter& operator=(const CountingSentWriter& other) = delete;

            ~CountingSentWriter()
            {
                size += writer->Available();
            }

            infra::SharedPtr<infra::StreamWriter> writer;
            std::size_t& size;
        };

    private:
        static EchoPolicy defaultPolicy;

        services::MethodSerializerFactory& serializerFactory;
        const EchoErrorPolicy& errorPolicy;
        EchoPolicy* policy = &defaultPolicy;

        infra::IntrusiveList<ServiceProxy> sendRequesters;
        ServiceProxy* sendingProxy = nullptr;
        std::size_t sendingProxySize = 0;
        infra::NotifyingSharedOptional<CountingSentWriter> countingSentWriter{ [this]()
            {
                StreamWriterDone();
            } };
        infra::SharedPtr<MethodSerializer> methodSerializer;
        bool partlySent = false;
        bool skipNextStream = false;

        infra::SharedPtr<infra::StreamReaderWithRewinding> readerPtr;
        std::optional<infra::LimitedStreamReaderWithRewinding> limitedReader;
        infra::ByteInputStreamReader emptyReader{ infra::ConstByteRange() };
        infra::SharedPtr<MethodDeserializer> methodDeserializer;
        infra::BoundedDeque<uint8_t>::WithMaxSize<32> receiveBuffer;
        std::optional<infra::BufferingStreamReader> bufferedReader;
        infra::AccessedBySharedPtr limitedReaderAccess;

        infra::SharedOptional<MethodDeserializerDummy> deserializerDummy;

        bool delayDataReceived = false;
        bool delayedDataReceived = false;
        bool requireInitialization = false;
    };
}

#endif
