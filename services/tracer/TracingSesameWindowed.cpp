#include "services/tracer/TracingSesameWindowed.hpp"

namespace services
{
    TracingSesameWindowed::TracingSesameWindowed(infra::BoundedDeque<uint8_t>& redReceivedMessage, infra::BoundedDeque<uint8_t>& blueReceivedMessage, uint8_t splitBuffers, SesameEncoded& delegate, Tracer& tracer, SesameInitializer& sesameInitializer)
        : SesameWindowed(redReceivedMessage, blueReceivedMessage, splitBuffers, delegate, sesameInitializer)
        , tracer(tracer)
    {}

    void TracingSesameWindowed::ReceivedInit(uint16_t newWindow)
    {
        tracer.Trace() << "SesameWindowed::ReceivedInit newWindow: " << newWindow;
    }

    void TracingSesameWindowed::ReceivedInitResponse(uint16_t newWindow)
    {
        tracer.Trace() << "SesameWindowed::ReceivedInitResponse newWindow: " << newWindow;
    }

    void TracingSesameWindowed::ReceivedReleaseWindow(SesameChannel channel, uint16_t oldWindow, uint16_t newWindow)
    {
        tracer.Trace() << "SesameWindowed::ReceivedReleaseWindow channel: " << (channel == SesameChannel::red ? "red" : "blue") << " from " << oldWindow << " to " << newWindow;
    }

    void TracingSesameWindowed::ForwardingReceivedMessage(infra::StreamReaderWithRewinding& reader)
    {
        tracer.Trace() << "SesameWindowed::ForwardingReceivedMessage ";

        std::size_t index = 0;

        while (index != reader.Available())
        {
            auto range = reader.PeekContiguousRange(index);
            tracer.Continue() << infra::AsHex(range);
            index += range.size();
        }
    }

    void TracingSesameWindowed::SendingInit(uint16_t newWindow)
    {
        tracer.Trace() << "SesameWindowed::SendingInit newWindow: " << newWindow;
    }

    void TracingSesameWindowed::SendingInitResponse(uint16_t newWindow)
    {
        tracer.Trace() << "SesameWindowed::SendingInitResponse newWindow: " << newWindow;
    }

    void TracingSesameWindowed::SendingReleaseWindow(SesameChannel channel, uint16_t deltaWindow)
    {
        tracer.Trace() << "SesameWindowed::SendingReleaseWindow channel: " << (channel == SesameChannel::red ? "red" : "blue") << " deltaWindow: " << deltaWindow;
    }

    void TracingSesameWindowed::SendingMessage([[maybe_unused]] infra::StreamWriter& writer, SesameChannel channel)
    {
        tracer.Trace() << "SesameWindowed::SendingMessage channel: " << (channel == SesameChannel::red ? "red" : "blue");
    }

    void TracingSesameWindowed::SettingOperational(SesameChannel channel, std::optional<std::size_t> requestedSize, uint16_t releasedWindow, uint16_t otherWindow)
    {
        tracer.Trace() << "SesameWindowed::SettingOperational channel: " << (channel == SesameChannel::red ? "red" : "blue") << " requestedSize: ";
        if (requestedSize)
            tracer.Continue() << *requestedSize;
        else
            tracer.Continue() << "none";
        tracer.Continue() << " releasedWindow: " << releasedWindow << " otherWindow " << otherWindow;
    }
}
