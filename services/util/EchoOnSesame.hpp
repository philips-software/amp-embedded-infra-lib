#ifndef SERVICES_ECHO_ON_SESAME_HPP
#define SERVICES_ECHO_ON_SESAME_HPP

#include "protobuf/echo/EchoOnStreams.hpp"
#include "services/util/Sesame.hpp"
#include <array>

namespace services
{
    class EchoOnSesame
        : public EchoOnStreams
        , public EchoInitialization
        , private SesameObserver
    {
    public:
        EchoOnSesame(Sesame& subject, services::MethodSerializerFactory& serializerFactory, const EchoErrorPolicy& errorPolicy = echoErrorPolicyAbortOnMessageFormatError);
        EchoOnSesame(Sesame& subject, services::MethodSerializerFactory& redSerializerFactory, services::MethodSerializerFactory& blueSerializerFactory, const services::EchoChannelRouting& routing, const EchoErrorPolicy& errorPolicy = echoErrorPolicyAbortOnMessageFormatError);

        void Reset() override;

        void Initialized() override;
        void SendMessageStreamAvailable(infra::SharedPtr<infra::StreamWriter>&& writer, SesameChannel channel) override;
        void ReceivedMessage(infra::SharedPtr<infra::StreamReaderWithRewinding>&& reader, SesameChannel channel) override;

    protected:
        void RequestSendStream(std::size_t size, EchoChannel channel) override;
        void ResetReading() override;

    private:
        std::array<std::optional<std::size_t>, 2> requestedSizes;
        bool initialized = false;
        bool resetting = false;
    };
}

#endif
