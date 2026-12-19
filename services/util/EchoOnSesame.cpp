#include "services/util/EchoOnSesame.hpp"
#include "infra/util/ReallyAssert.hpp"
#include <algorithm>
#include <utility>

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

    EchoOnSesame::EchoOnSesame(Sesame& subject, services::MethodSerializerFactory& redSerializerFactory, services::MethodSerializerFactory& blueSerializerFactory, const services::EchoChannelRouting& routing, const EchoErrorPolicy& errorPolicy)
        : EchoOnStreams(redSerializerFactory, blueSerializerFactory, routing, errorPolicy)
        , SesameObserver(subject)
    {}

    void EchoOnSesame::Reset()
    {
        resetting = true;
        EchoOnStreams::Reset();
        initialized = false;
        for (auto& requestedSize : requestedSizes)
            requestedSize.reset();

        infra::Subject<EchoInitializationObserver>::NotifyObservers([](auto& observer)
            {
                observer.Reset();
            });

        SesameObserver::Subject().Reset();
        resetting = false;
    }

    void EchoOnSesame::Initialized()
    {
        SesameObserver::Subject().ResetReading();
        EchoOnStreams::Initialized();

        infra::Subject<EchoInitializationObserver>::NotifyObservers([](auto& observer)
            {
                observer.Initialized();
            });

        initialized = true;

        for (auto channel : { EchoChannel::red, EchoChannel::blue })
        {
            auto& requestedSize = requestedSizes[static_cast<std::size_t>(channel)];
            if (requestedSize != std::nullopt)
                RequestSendStream(*std::exchange(requestedSize, std::nullopt), channel);
        }
    }

    void EchoOnSesame::SendMessageStreamAvailable(infra::SharedPtr<infra::StreamWriter>&& writer, SesameChannel channel)
    {
        EchoOnStreams::SendStreamAvailable(std::move(writer), ToEchoChannel(channel));
    }

    void EchoOnSesame::ReceivedMessage(infra::SharedPtr<infra::StreamReaderWithRewinding>&& reader, SesameChannel channel)
    {
        if (!resetting)
            DataReceived(std::move(reader), ToEchoChannel(channel));
    }

    void EchoOnSesame::RequestSendStream(std::size_t size, EchoChannel channel)
    {
        if (initialized)
            SesameObserver::Subject().RequestSendMessage(std::min(size, SesameObserver::Subject().MaxSendMessageSize()), ToSesameChannel(channel));
        else
            requestedSizes[static_cast<std::size_t>(channel)] = size;
    }

    void EchoOnSesame::ResetReading()
    {
        SesameObserver::Subject().ResetReading();
        EchoOnStreams::ResetReading();
    }
}
