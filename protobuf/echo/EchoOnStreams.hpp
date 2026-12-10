#ifndef PROTOBUF_ECHO_ON_STREAMS_HPP
#define PROTOBUF_ECHO_ON_STREAMS_HPP

#include "infra/stream/BufferingStreamReader.hpp"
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
        EchoOnStreams(services::MethodSerializerFactory& redSerializerFactory, services::MethodSerializerFactory& blueSerializerFactory, const EchoChannelRouting& routing, const EchoErrorPolicy& errorPolicy = echoErrorPolicyAbortOnMessageFormatError);
        ~EchoOnStreams();

        void SetPolicy(EchoPolicy& policy) override;
        void RequestSend(ServiceProxy& serviceProxy) override;
        void ServiceDone(EchoChannel channel) override;
        void CancelRequestSend(ServiceProxy& serviceProxy) override;
        services::MethodSerializerFactory& SerializerFactory(EchoChannel channel) override;
        EchoChannel ChannelForService(uint32_t serviceId) const override;

    protected:
        virtual void Reset();
        virtual infra::SharedPtr<MethodSerializer> GrantSend(ServiceProxy& proxy);
        virtual infra::SharedPtr<MethodDeserializer> StartingMethod(EchoChannel channel, uint32_t serviceId, uint32_t methodId, infra::SharedPtr<MethodDeserializer>&& deserializer);
        virtual void RequestSendStream(std::size_t size, EchoChannel channel) = 0;

        void SendStreamAvailable(infra::SharedPtr<infra::StreamWriter>&& writer, EchoChannel channel = EchoChannel::red);
        void DataReceived(infra::SharedPtr<infra::StreamReaderWithRewinding>&& reader, EchoChannel channel = EchoChannel::red);
        void Initialized();
        virtual void MethodContents(EchoChannel channel, infra::SharedPtr<infra::StreamReaderWithRewinding>&& reader);
        virtual void ReleaseDeserializer(EchoChannel channel);
        virtual void ResetReading();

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

        struct ChannelState
        {
            ChannelState(EchoOnStreams& owner, EchoChannel channel);

            EchoOnStreams& owner;
            EchoChannel channel;
            infra::IntrusiveList<ServiceProxy> sendRequesters;
            ServiceProxy* sendingProxy = nullptr;
            std::size_t sendingProxySize = 0;
            infra::NotifyingSharedOptional<CountingSentWriter> countingSentWriter;
            infra::SharedPtr<MethodSerializer> methodSerializer;
            bool partlySent = false;
            bool skipNextStream = false;
            infra::SharedPtr<infra::StreamReaderWithRewinding> readerPtr;
            std::optional<infra::LimitedStreamReaderWithRewinding> limitedReader;
            infra::SharedPtr<MethodDeserializer> methodDeserializer;
            infra::BoundedDeque<uint8_t>::WithMaxSize<32> receiveBuffer;
            std::optional<infra::BufferingStreamReader> bufferedReader;
            infra::AccessedBySharedPtr limitedReaderAccess;
            infra::SharedOptional<MethodDeserializerDummy> deserializerDummy;
            bool delayDataReceived = false;
            bool delayedDataReceived = false;
        };

    private:
        ChannelState& StateForChannel(EchoChannel channel);
        const ChannelState& StateForChannel(EchoChannel channel) const;
        void TryGrantSend(ChannelState& channelState);
        void StreamWriterDone(ChannelState& channelState);
        void DataReceivedInReader(ChannelState& channelState);
        void StartReceiveMessage(ChannelState& channelState);
        void ContinueReceiveMessage(ChannelState& channelState);
        void StartMethod(ChannelState& channelState, uint32_t serviceId, uint32_t methodId, uint32_t size);
        void LimitedReaderDone(ChannelState& channelState);
        void ReleaseReader(ChannelState& channelState);
        void ResetChannel(ChannelState& channelState);
        void InitializedChannel(ChannelState& channelState);

    private:
        static EchoPolicy defaultPolicy;

        services::MethodSerializerFactory& redSerializerFactory;
        services::MethodSerializerFactory& blueSerializerFactory;
        bool independentChannels;
        const EchoChannelRouting& routing;
        const EchoErrorPolicy& errorPolicy;
        EchoPolicy* policy = &defaultPolicy;
        ChannelState redChannel;
        ChannelState blueChannel;
    };
}

#endif
