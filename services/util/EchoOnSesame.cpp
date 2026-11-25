#include "services/util/EchoOnSesame.hpp"
#include "infra/syntax/ProtoParser.hpp"
#include "infra/util/ReallyAssert.hpp"

namespace services
{
    namespace
    {
        SesameChannel ToSesameChannel(EchoChannel channel)
        {
            static_assert(static_cast<uint8_t>(EchoChannel::red) == static_cast<uint8_t>(SesameChannel::red));
            static_assert(static_cast<uint8_t>(EchoChannel::blue) == static_cast<uint8_t>(SesameChannel::blue));
            return static_cast<SesameChannel>(channel);
        }

        EchoChannel ToEchoChannel(SesameChannel channel)
        {
            static_assert(static_cast<uint8_t>(SesameChannel::red) == static_cast<uint8_t>(EchoChannel::red));
            static_assert(static_cast<uint8_t>(SesameChannel::blue) == static_cast<uint8_t>(EchoChannel::blue));
            return static_cast<EchoChannel>(channel);
        }
    }

    EchoOnSesame::EchoOnSesame(Sesame& subject, services::MethodSerializerFactory& serializerFactory, const EchoErrorPolicy& errorPolicy)
        : EchoOnStreams(serializerFactory, errorPolicy)
        , SesameObserver(subject)
    {}

    void EchoOnSesame::Reset()
    {
        resetting = true;
        EchoOnStreams::Reset();
        pendingReader = nullptr;
        pendingChannel.reset();
        receivingChannel.reset();
        initialized = false;
        requestedSize.reset();
        requestedChannel = SesameChannel::red;

        infra::Subject<EchoInitializationObserver>::NotifyObservers([](auto& observer)
            {
                observer.Reset();
            });

        SesameObserver::Subject().Reset();
        resetting = false;
    }

    void EchoOnSesame::ServiceDone()
    {
        EchoOnStreams::ServiceDone();

        if (!HasIncompleteMessage())
        {
            receivingChannel.reset();

            if (pendingChannel != std::nullopt)
            {
                auto reader = std::move(pendingReader);
                pendingReader = nullptr;
                auto channel = *pendingChannel;
                pendingChannel.reset();
                ReceivedMessage(std::move(reader), channel);
            }
        }
    }

    void EchoOnSesame::Initialized()
    {
        EchoOnStreams::Initialized();

        infra::Subject<EchoInitializationObserver>::NotifyObservers([](auto& observer)
            {
                observer.Initialized();
            });

        initialized = true;

        if (requestedSize != std::nullopt)
            RequestSendStream(*std::exchange(requestedSize, std::nullopt));
    }

    void EchoOnSesame::SendMessageStreamAvailable(infra::SharedPtr<infra::StreamWriter>&& writer, [[maybe_unused]] SesameChannel channel)
    {
        EchoOnStreams::SendStreamAvailable(std::move(writer));
    }

    void EchoOnSesame::ReceivedMessage(infra::SharedPtr<infra::StreamReaderWithRewinding>&& reader, SesameChannel channel)
    {
        if (resetting)
            return;

        if (HasIncompleteMessage() && receivingChannel != channel)
        {
            really_assert(pendingReader == nullptr);
            pendingReader = std::move(reader);
            pendingChannel = channel;
            return;
        }

        if (receivingChannel == channel || ReceiveOnConfiguredChannel(*reader, channel))
            DataReceived(std::move(reader));
    }

    void EchoOnSesame::RequestSendStream(std::size_t size)
    {
        if (initialized)
            SesameObserver::Subject().RequestSendMessage(std::min(size, SesameObserver::Subject().MaxSendMessageSize()), requestedChannel);
        else
            // Before initialization, the maximum window advertised is not yet known, so postpone the RequestSendMessage until initialized
            requestedSize = size;
    }

    void EchoOnSesame::ResetReading()
    {
        SesameObserver::Subject().ResetReading();
        EchoOnStreams::ResetReading();
    }

    void EchoOnSesame::SendingProxySelected(ServiceProxy& proxy)
    {
        requestedChannel = ToSesameChannel(proxy.Channel());
    }

    bool EchoOnSesame::ReceiveOnConfiguredChannel(infra::StreamReaderWithRewinding& reader, SesameChannel channel)
    {
        auto marker = reader.ConstructSaveMarker();
        infra::DataInputStream::WithErrorPolicy stream(reader, infra::softFail);
        infra::StreamErrorPolicy formatErrorPolicy(infra::softFail);
        infra::ProtoParser parser(stream, formatErrorPolicy);
        auto serviceId = static_cast<uint32_t>(parser.GetVarInt());
        reader.Rewind(marker);

        if (stream.Failed() || formatErrorPolicy.Failed())
        {
            receivingChannel = channel;
            return true;
        }

        Service* configuredService = nullptr;
        static_cast<services::Echo&>(*this).NotifyObservers([serviceId, &configuredService](auto& service)
            {
                if (service.AcceptsService(serviceId))
                {
                    configuredService = &service;
                    return true;
                }

                return false;
            });

        auto configuredChannel = configuredService == nullptr ? ToEchoChannel(channel) : configuredService->Channel();
        auto onConfiguredChannel = configuredChannel == ToEchoChannel(channel);

        if (onConfiguredChannel)
            receivingChannel = channel;

        return onConfiguredChannel;
    }
}
