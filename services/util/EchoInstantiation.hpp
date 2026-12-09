#ifndef SERVICES_UTIL_ECHO_INSTANTIATION_HPP
#define SERVICES_UTIL_ECHO_INSTANTIATION_HPP

#include "infra/util/Function.hpp"
#ifdef EMIL_HAL_GENERIC
#include "hal/generic/UartGeneric.hpp"
#endif
#include "infra/util/BoundedVector.hpp"
#include "protobuf/echo/ServiceForwarder.hpp"
#include "services/util/EchoOnMessageCommunication.hpp"
#include "services/util/EchoOnSesame.hpp"
#include "services/util/MessageCommunicationCobs.hpp"
#include "services/util/MessageCommunicationWindowed.hpp"
#include "services/util/SesameInstantiation.hpp"

namespace main_
{
    template<std::size_t MessageSize>
    struct EchoOnSerialCommunication
    {
        explicit EchoOnSerialCommunication(hal::SerialCommunication& serialCommunication, services::MethodSerializerFactory& serializerFactory)
            : cobs(serialCommunication)
            , echo(windowed, serializerFactory)
        {}

        services::MessageCommunicationCobs::WithMaxMessageSize<MessageSize> cobs;
        services::MessageCommunicationWindowed::WithReceiveBuffer<MessageSize> windowed{ cobs };
        services::EchoOnMessageCommunication echo;
    };

    struct EchoOnSesame
        : public services::Stoppable
    {
        template<std::size_t MessageSize, uint8_t SplitBuffers = 2>
        struct WithMessageSize;

        EchoOnSesame(Sesame::StorageBase& storage, hal::BufferedSerialCommunication& serialCommunication, services::MethodSerializerFactory& redSerializerFactory, services::MethodSerializerFactory& blueSerializerFactory);

        void Reset();

        // Implementation of Stoppable
        void Stop(const infra::Function<void()>& onDone) override;

        Sesame sesame;
        services::EchoOnSesame echo;
    };

    template<std::size_t MessageSize, uint8_t SplitBuffers>
    struct EchoOnSesame::WithMessageSize
        : private Sesame::Storage<MessageSize, SplitBuffers>
        , EchoOnSesame
    {
        WithMessageSize(hal::BufferedSerialCommunication& serialCommunication, services::MethodSerializerFactory& redSerializerFactory, services::MethodSerializerFactory& blueSerializerFactory)
            : EchoOnSesame(static_cast<Sesame::StorageBase&>(*this), serialCommunication, redSerializerFactory, blueSerializerFactory)
        {}
    };

#ifdef EMIL_HAL_GENERIC
    template<std::size_t MessageSize, uint8_t SplitBuffers = 2>
    struct EchoOnUart
        : services::Stoppable
    {
        explicit EchoOnUart(infra::BoundedConstString portName, const hal::UartGeneric::Config& config = {})
            : uart(infra::AsStdString(portName), config)
        {}

        void Stop(const infra::Function<void()>& onDone) override
        {
            echoOnSesame.Stop(onDone);
        }

        hal::UartGeneric uart;
        services::MethodSerializerFactory::OnHeap redSerializerFactory;
        services::MethodSerializerFactory::OnHeap blueSerializerFactory;
        hal::BufferedSerialCommunicationOnUnbuffered::WithStorage<MessageSize> bufferedSerial{ uart };
        main_::EchoOnSesame::WithMessageSize<MessageSize, SplitBuffers> echoOnSesame{ this->bufferedSerial, this->redSerializerFactory, this->blueSerializerFactory };

        services::Echo& echo{ echoOnSesame.echo };
    };
#endif

    template<std::size_t MessageSize, std::size_t MaxServices>
    class EchoForwarder
    {
    public:
        EchoForwarder(services::Echo& from, services::Echo& to)
            : from(from)
            , to(to)
        {}

        void AddService(uint32_t serviceId, uint32_t responseId, services::EchoChannel channel = services::EchoChannel::red)
        {
            AddForwarder(from, serviceId, to, channel);
            AddForwarder(to, responseId, from, channel);
        }

        void AddRequest(uint32_t serviceId, services::EchoChannel channel = services::EchoChannel::red)
        {
            AddForwarder(from, serviceId, to, channel);
        }

        void AddResponse(uint32_t responseId, services::EchoChannel channel = services::EchoChannel::red)
        {
            AddForwarder(to, responseId, from, channel);
        }

    private:
        void AddForwarder(services::Echo& forwardFrom, uint32_t id, services::Echo& forwardTo, services::EchoChannel channel)
        {
            forwarders.emplace_back(forwardFrom, id, forwardTo, channel);
        }

    private:
        services::Echo& from;
        services::Echo& to;

        typename infra::BoundedVector<services::ServiceForwarder>::template WithMaxSize<MaxServices> forwarders;
    };

    template<std::size_t MessageSize, std::size_t MaxServices>
    struct EchoForwarderToSerialCommunication
    {
        EchoForwarderToSerialCommunication(services::Echo& from, hal::SerialCommunication& toSerial, services::MethodSerializerFactory& serializerFactory)
            : to(toSerial, serializerFactory)
            , echoForwarder(from, to.echo)
        {}

        EchoOnSerialCommunication<MessageSize> to;
        EchoForwarder<MessageSize, MaxServices> echoForwarder;
    };

    template<std::size_t MessageSize, std::size_t MaxServices, uint8_t SplitBuffers = 2>
    struct EchoForwarderToSesame
    {
        EchoForwarderToSesame(services::Echo& from, hal::SerialCommunication& toSerial, services::MethodSerializerFactory& redSerializerFactory, services::MethodSerializerFactory& blueSerializerFactory)
            : bufferedSerial(toSerial)
            , to(bufferedSerial, redSerializerFactory, blueSerializerFactory)
            , echoForwarder(from, to.echo)
        {}

        hal::BufferedSerialCommunicationOnUnbuffered::WithStorage<MessageSize> bufferedSerial;
        EchoOnSesame::WithMessageSize<MessageSize, SplitBuffers> to;
        EchoForwarder<MessageSize, MaxServices> echoForwarder;
    };
}

#endif
