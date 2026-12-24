#include "services/util/SesameWindowed.hpp"
#include "infra/stream/BoundedDequeOutputStream.hpp"
#include "infra/util/ReallyAssert.hpp"
#include <algorithm>
#include <limits>

namespace services
{
    SesameWindowed::SesameWindowed(infra::BoundedDeque<uint8_t>& redReceivedMessage, infra::BoundedDeque<uint8_t>& blueReceivedMessage, uint8_t splitBuffers, SesameEncoded& delegate, SesameInitializer& sesameInitializer)
        : SesameEncodedObserver(delegate)
        , redChannel(redReceivedMessage)
        , blueChannel(blueReceivedMessage)
        , splitBuffers(splitBuffers)
        , sesameInitializer(sesameInitializer)
        , ownBufferSize(static_cast<uint16_t>(SesameEncodedObserver::Subject().MaxSendMessageSize()))
        , releaseWindowSize(static_cast<uint16_t>(SesameEncodedObserver::Subject().WorstCaseEncodedMessageSize(sizeof(PacketReleaseWindow))))
        , state(std::in_place_type_t<StateSendingInit>(), *this)
    {
        state->Request();
    }

    void SesameWindowed::RequestSendMessage(std::size_t size, SesameChannel channel)
    {
        assert(size <= MaxSendMessageSize());
        requestedSendMessageChannel = channel;
        state->RequestSendMessage(size);
    }

    SesameWindowed::Operation SesameWindowed::ToMessageOperation(SesameChannel channel)
    {
        static_assert(static_cast<uint8_t>(SesameChannel::red) == 0);
        static_assert(static_cast<uint8_t>(SesameChannel::blue) == 1);
        static_assert(static_cast<uint8_t>(Operation::messageRed) + 2 == static_cast<uint8_t>(Operation::messageBlue));
        return static_cast<Operation>(static_cast<uint8_t>(Operation::messageRed) + 2 * static_cast<uint8_t>(channel));
    }

    SesameChannel SesameWindowed::ToChannel(Operation operation)
    {
        static_assert(static_cast<uint8_t>(SesameChannel::red) == 0);
        static_assert(static_cast<uint8_t>(SesameChannel::blue) == 1);
        static_assert(static_cast<uint8_t>(Operation::messageRed) + 2 == static_cast<uint8_t>(Operation::messageBlue));
        return static_cast<SesameChannel>((static_cast<uint8_t>(operation) - static_cast<uint8_t>(Operation::messageRed)) / 2);
    }

    SesameWindowed::Operation SesameWindowed::ToReleaseWindowOperation(SesameChannel channel)
    {
        return channel == SesameChannel::red ? Operation::releaseWindowRed : Operation::releaseWindowBlue;
    }

    SesameWindowed::Channel::Channel(infra::BoundedDeque<uint8_t>& receivedMessage)
        : receivedMessage(receivedMessage)
    {}

    void SesameWindowed::Channel::Reset()
    {
        currentReceiveMessageSize = 0;
        currentReceiveMessageReader = std::nullopt;
        readerAccess.SetAction(infra::emptyFunction);
        otherAvailableWindow = 0;
        releasedWindow = 0;
        controlReleasedWindow = 0;
        requestedSendMessageSize = std::nullopt;
        receivedMessage.clear();
    }

    void SesameWindowed::Channel::ResetReading()
    {
        readerAccess.SetAction([this]()
            {
                currentReceiveMessageReader = std::nullopt;
                currentReceiveMessageSize = 0;
                receivedMessage.clear();
            });
    }

    bool SesameWindowed::Channel::Receiving() const
    {
        return currentReceiveMessageReader != std::nullopt || readerAccess.Referenced();
    }

    bool SesameWindowed::Channel::HasSavedMessages() const
    {
        return !receivedMessage.empty();
    }

    std::size_t SesameWindowed::MaxSendMessageSize() const
    {
        assert(initialized);
        return SesameEncodedObserver::Subject().WorstCaseDecodedMessageSize((maxUsableBufferSize - releaseWindowSize) / splitBuffers) - sizeof(Operation);
    }

    void SesameWindowed::Reset()
    {
        SesameEncodedObserver::Subject().Reset();
        assert(!redChannel.Receiving());
        assert(!blueChannel.Receiving());
        initialized = false;
        requestingInitialization = false;
        sentInitResponse = false;
        maxUsableBufferSize = 0;
        sendInitResponse = false;
        sending = false;
        requestedSendMessageChannel = SesameChannel::red;
        redChannel.Reset();
        blueChannel.Reset();
        // Now wait for an init message to be received; use state Operational for this
        state.Emplace<StateOperational>(*this);
    }

    void SesameWindowed::ResetReading()
    {
        redChannel.ResetReading();
        blueChannel.ResetReading();
    }

    void SesameWindowed::ReceivedInit(uint16_t newWindow)
    {}

    void SesameWindowed::ReceivedInitResponse(uint16_t newWindow)
    {}

    void SesameWindowed::ReceivedReleaseWindow([[maybe_unused]] SesameChannel channel, [[maybe_unused]] uint16_t oldWindow, [[maybe_unused]] uint16_t newWindow)
    {}

    void SesameWindowed::ForwardingReceivedMessage(infra::StreamReaderWithRewinding& reader)
    {}

    void SesameWindowed::SendingInit(uint16_t newWindow)
    {}

    void SesameWindowed::SendingInitResponse(uint16_t newWindow)
    {}

    void SesameWindowed::SendingReleaseWindow([[maybe_unused]] SesameChannel channel, [[maybe_unused]] uint16_t deltaWindow)
    {}

    void SesameWindowed::SendingMessage([[maybe_unused]] infra::StreamWriter& writer, [[maybe_unused]] SesameChannel channel)
    {}

    void SesameWindowed::SettingOperational([[maybe_unused]] SesameChannel channel, [[maybe_unused]] std::optional<std::size_t> requestedSize, [[maybe_unused]] uint16_t releasedWindow, [[maybe_unused]] uint16_t otherWindow)
    {}

    void SesameWindowed::Initialized()
    {
        std::abort();
    }

    void SesameWindowed::SendMessageStreamAvailable(infra::SharedPtr<infra::StreamWriter>&& writer)
    {
        state->SendMessageStreamAvailable(std::move(writer));
    }

    void SesameWindowed::MessageSent(std::size_t encodedSize)
    {
        state->MessageSent(encodedSize);
    }

    void SesameWindowed::ReceivedMessage(infra::StreamReaderWithRewinding& reader, std::size_t encodedSize)
    {
        infra::DataInputStream::WithErrorPolicy stream(reader, infra::noFail);
        auto operation = stream.Extract<Operation>();
        switch (operation)
        {
            case Operation::init:
            {
                auto window = stream.Extract<infra::LittleEndian<uint16_t>>();
                sesameInitializer.InitInformationReceived(reader);
                ReceivedInit(window);
                requestingInitialization = true;
                sesameInitializer.InitializationRequested([this, window]()
                    {
                        redChannel.otherAvailableWindow = window;
                        blueChannel.otherAvailableWindow = window;
                        sendInitResponse = true;
                        requestingInitialization = false;
                        ReceivedInitialize();
                        SetNextState();
                    });
                break;
            }
            case Operation::initResponse:
            {
                auto window = stream.Extract<infra::LittleEndian<uint16_t>>();
                redChannel.otherAvailableWindow = window;
                blueChannel.otherAvailableWindow = window;
                ReceivedInitResponse(window);
                redChannel.controlReleasedWindow = static_cast<uint16_t>(encodedSize);
                sesameInitializer.InitInformationReceived(reader);
                // When peers send an init message at the same time, both will respond with an init response.
                // In that case, the first init response received will already trigger ReceivedInitialize()
                if (!sentInitResponse && !requestingInitialization)
                    ReceivedInitialize();
                break;
            }
            case Operation::releaseWindowRed:
            case Operation::releaseWindowBlue:
                if (initialized)
                {
                    auto channel = operation == Operation::releaseWindowRed ? SesameChannel::red : SesameChannel::blue;
                    auto& channelAdministration = ChannelFor(channel);
                    channelAdministration.controlReleasedWindow += encodedSize;
                    auto oldOtherAvailableWindow = channelAdministration.otherAvailableWindow;
                    channelAdministration.otherAvailableWindow += stream.Extract<infra::LittleEndian<uint16_t>>();
                    ReceivedReleaseWindow(channel, oldOtherAvailableWindow, channelAdministration.otherAvailableWindow);
                }
                break;
            case Operation::messageRed:
            case Operation::messageBlue:
                if (initialized)
                {
                    auto channel = ToChannel(operation);
                    auto& channelAdministration = ChannelFor(channel);
                    SaveReceivedMessage(reader, encodedSize, channelAdministration);
                    TryForwardReceivedMessage(channelAdministration, channel);
                }
                break;
        }

        SetNextState();
    }

    void SesameWindowed::ReceivedInitialize()
    {
        maxUsableBufferSize = std::min<uint16_t>(SesameEncodedObserver::Subject().MaxSendMessageSize(), redChannel.otherAvailableWindow);
        initialized = true;
        GetObserver().Initialized();
    }

    SesameWindowed::Channel& SesameWindowed::ChannelFor(SesameChannel channel)
    {
        if (channel == SesameChannel::red)
            return redChannel;
        else
            return blueChannel;
    }

    const SesameWindowed::Channel& SesameWindowed::ChannelFor(SesameChannel channel) const
    {
        if (channel == SesameChannel::red)
            return redChannel;
        else
            return blueChannel;
    }

    uint16_t SesameWindowed::ReleasedWindow(SesameChannel channel) const
    {
        const auto& channelAdministration = ChannelFor(channel);
        return channelAdministration.controlReleasedWindow + channelAdministration.releasedWindow;
    }

    void SesameWindowed::SaveReceivedMessage(infra::StreamReader& reader, std::size_t encodedSize, Channel& channelAdministration)
    {
        auto payloadSize = static_cast<uint16_t>(reader.Available());
        really_assert(encodedSize >= payloadSize + minimumEncodingOverhead && encodedSize - payloadSize - minimumEncodingOverhead <= std::numeric_limits<uint8_t>::max());

        infra::BoundedDequeOutputStream stream(channelAdministration.receivedMessage);

        stream << payloadSize << static_cast<uint8_t>(encodedSize - payloadSize - minimumEncodingOverhead);
        while (!reader.Empty())
            stream << reader.ExtractContiguousRange(std::numeric_limits<uint16_t>::max());
    }

    void SesameWindowed::TryForwardReceivedMessage(Channel& channelAdministration, SesameChannel channel)
    {
        if (channelAdministration.currentReceiveMessageReader == std::nullopt && channelAdministration.HasSavedMessages())
        {
            infra::BoundedDequeInputStream stream(channelAdministration.receivedMessage);
            channelAdministration.currentReceiveMessageSize = stream.Extract<uint16_t>();
            auto encodedSize = static_cast<uint16_t>(channelAdministration.currentReceiveMessageSize + minimumEncodingOverhead + stream.Extract<uint8_t>());
            channelAdministration.receivedMessage.erase(channelAdministration.receivedMessage.begin(), channelAdministration.receivedMessage.begin() + receivedMessageHeaderSize);

            channelAdministration.currentReceiveMessageReader.emplace(std::in_place, channelAdministration.receivedMessage, channelAdministration.currentReceiveMessageSize);
            ForwardReceivedMessage(channelAdministration, channel, encodedSize);
        }
    }

    void SesameWindowed::ForwardReceivedMessage(Channel& channelAdministration, SesameChannel channel, uint16_t encodedSize)
    {
        channelAdministration.readerAccess.SetAction([this, channel, encodedSize]()
            {
                auto& channelAdministration = ChannelFor(channel);
                channelAdministration.releasedWindow += encodedSize;
                channelAdministration.currentReceiveMessageReader = std::nullopt;
                channelAdministration.receivedMessage.erase(channelAdministration.receivedMessage.begin(), channelAdministration.receivedMessage.begin() + channelAdministration.currentReceiveMessageSize);
                TryForwardReceivedMessage(channelAdministration, channel);
                SetNextState();
            });

        ForwardingReceivedMessage(*channelAdministration.currentReceiveMessageReader);
        GetObserver().ReceivedMessage(channelAdministration.readerAccess.MakeShared(*channelAdministration.currentReceiveMessageReader), channel);
    }

    bool SesameWindowed::HasReceivingChannels() const
    {
        return redChannel.Receiving() || blueChannel.Receiving();
    }

    std::optional<SesameChannel> SesameWindowed::RequestedSendMessageChannel() const
    {
        if (RequestedSendMessageSize(nextSendMessageChannel) != std::nullopt
            && SesameEncodedObserver::Subject().WorstCaseEncodedMessageSize(*RequestedSendMessageSize(nextSendMessageChannel) + 1) + releaseWindowSize <= ChannelFor(nextSendMessageChannel).otherAvailableWindow)
            return nextSendMessageChannel;

        auto otherChannel = nextSendMessageChannel == SesameChannel::red ? SesameChannel::blue : SesameChannel::red;
        if (RequestedSendMessageSize(otherChannel) != std::nullopt
            && SesameEncodedObserver::Subject().WorstCaseEncodedMessageSize(*RequestedSendMessageSize(otherChannel) + 1) + releaseWindowSize <= ChannelFor(otherChannel).otherAvailableWindow)
            return otherChannel;

        return std::nullopt;
    }

    std::optional<std::size_t> SesameWindowed::RequestedSendMessageSize(SesameChannel channel) const
    {
        return ChannelFor(channel).requestedSendMessageSize;
    }

    void SesameWindowed::ResetRequestedSendMessage(SesameChannel channel)
    {
        ChannelFor(channel).requestedSendMessageSize = std::nullopt;
    }

    void SesameWindowed::SetNextState()
    {
        if (!sending && initialized)
        {
            auto requestedChannel = RequestedSendMessageChannel();
            if (sendInitResponse)
            {
                if (!HasReceivingChannels())
                    state.Emplace<StateSendingInitResponse>(*this).Request();
            }
            else if (requestedChannel != std::nullopt)
                state.Emplace<StateSendingMessage>(*this, *requestedChannel).Request();
            else
            {
                auto dueRelease = [this](SesameChannel channel)
                {
                    return ReleasedWindow(channel) >= (ownBufferSize - releaseWindowSize) / splitBuffers
                        && releaseWindowSize <= ChannelFor(channel).otherAvailableWindow;
                };
                auto releaseChannel = dueRelease(nextSendMessageChannel)
                    ? std::optional<SesameChannel>(nextSendMessageChannel)
                    : std::nullopt;
                auto otherChannel = nextSendMessageChannel == SesameChannel::red ? SesameChannel::blue : SesameChannel::red;
                if (releaseChannel == std::nullopt && dueRelease(otherChannel))
                    releaseChannel = otherChannel;

                if (releaseChannel != std::nullopt)
                    state.Emplace<StateSendingReleaseWindow>(*this, *releaseChannel).Request();
                else
                    state.Emplace<StateOperational>(*this);
            }
        }
    }

    SesameWindowed::PacketInit::PacketInit(uint16_t window)
        : window(window)
    {}

    SesameWindowed::PacketInitResponse::PacketInitResponse(uint16_t window)
        : window(window)
    {}

    SesameWindowed::PacketReleaseWindow::PacketReleaseWindow(Operation operation, uint16_t window)
        : operation(operation)
        , window(window)
    {}

    SesameWindowed::State::State(SesameWindowed& communication)
        : communication(communication)
    {}

    void SesameWindowed::State::Request()
    {
        std::abort();
    }

    void SesameWindowed::State::RequestSendMessage(std::size_t size)
    {
        communication.ChannelFor(communication.requestedSendMessageChannel).requestedSendMessageSize = size;
    }

    void SesameWindowed::State::SendMessageStreamAvailable(infra::SharedPtr<infra::StreamWriter>&& writer)
    {
        std::abort();
    }

    void SesameWindowed::State::MessageSent(std::size_t encodedSize)
    {
        communication.sending = false;
        communication.SetNextState();
    }

    SesameWindowed::StateSendingInit::StateSendingInit(SesameWindowed& communication)
        : State(communication)
    {
        communication.sending = true;
    }

    void SesameWindowed::StateSendingInit::Request()
    {
        communication.SesameEncodedObserver::Subject().RequestSendMessage(sizeof(PacketInit) + communication.sesameInitializer.InitInformation().size());
    }

    void SesameWindowed::StateSendingInit::SendMessageStreamAvailable(infra::SharedPtr<infra::StreamWriter>&& writer)
    {
        communication.SendingInit(communication.ownBufferSize);
        infra::DataOutputStream::WithErrorPolicy stream(*writer);
        stream << PacketInit(communication.ownBufferSize) << communication.sesameInitializer.InitInformation();
    }

    void SesameWindowed::StateSendingInit::MessageSent(std::size_t encodedSize)
    {
        // Init messages do not count against window size
        communication.sending = false;
        communication.SetNextState();
    }

    SesameWindowed::StateSendingInitResponse::StateSendingInitResponse(SesameWindowed& communication)
        : State(communication)
    {
        communication.sending = true;
        communication.sentInitResponse = true;
    }

    void SesameWindowed::StateSendingInitResponse::Request()
    {
        communication.SesameEncodedObserver::Subject().RequestSendMessage(sizeof(PacketInitResponse) + communication.sesameInitializer.InitInformation().size());
    }

    void SesameWindowed::StateSendingInitResponse::SendMessageStreamAvailable(infra::SharedPtr<infra::StreamWriter>&& writer)
    {
        communication.SendingInitResponse(communication.ownBufferSize);
        infra::DataOutputStream::WithErrorPolicy stream(*writer);
        stream << PacketInitResponse(communication.ownBufferSize) << communication.sesameInitializer.InitInformation();

        communication.redChannel.controlReleasedWindow = 0;
        communication.redChannel.releasedWindow = 0;
        communication.blueChannel.controlReleasedWindow = 0;
        communication.blueChannel.releasedWindow = 0;
        communication.sendInitResponse = false;
    }

    void SesameWindowed::StateSendingInitResponse::MessageSent(std::size_t encodedSize)
    {
        communication.redChannel.otherAvailableWindow -= encodedSize;
        communication.sending = false;
        communication.SetNextState();
    }

    SesameWindowed::StateOperational::StateOperational(SesameWindowed& communication)
        : State(communication)
    {
        auto channel = communication.RequestedSendMessageChannel().value_or(communication.requestedSendMessageChannel);
        communication.SettingOperational(channel, communication.RequestedSendMessageSize(channel), communication.ReleasedWindow(channel), communication.ChannelFor(channel).otherAvailableWindow);
    }

    void SesameWindowed::StateOperational::RequestSendMessage(std::size_t size)
    {
        communication.ChannelFor(communication.requestedSendMessageChannel).requestedSendMessageSize = size;
        communication.SetNextState();
    }

    SesameWindowed::StateSendingMessage::StateSendingMessage(SesameWindowed& communication, SesameChannel channel)
        : State(communication)
        , channel(channel)
        , requestedSize(*communication.RequestedSendMessageSize(channel) + 1)
    {
        communication.sending = true;
    }

    void SesameWindowed::StateSendingMessage::Request()
    {
        communication.SesameEncodedObserver::Subject().RequestSendMessage(requestedSize);
    }

    void SesameWindowed::StateSendingMessage::SendMessageStreamAvailable(infra::SharedPtr<infra::StreamWriter>&& writer)
    {
        communication.SendingMessage(*writer, channel);
        infra::DataOutputStream::WithErrorPolicy stream(*writer);
        stream << ToMessageOperation(channel);

        communication.ResetRequestedSendMessage(channel);
        communication.GetObserver().SendMessageStreamAvailable(std::move(writer), channel);
    }

    void SesameWindowed::StateSendingMessage::MessageSent(std::size_t encodedSize)
    {
        communication.ChannelFor(channel).otherAvailableWindow -= encodedSize;

        communication.sending = false;
        communication.nextSendMessageChannel = channel == SesameChannel::red ? SesameChannel::blue : SesameChannel::red;
        communication.SetNextState();
    }

    SesameWindowed::StateSendingReleaseWindow::StateSendingReleaseWindow(SesameWindowed& communication, SesameChannel channel)
        : State(communication)
        , channel(channel)
    {
        communication.sending = true;
    }

    void SesameWindowed::StateSendingReleaseWindow::Request()
    {
        communication.SesameEncodedObserver::Subject().RequestSendMessage(sizeof(PacketReleaseWindow));
    }

    void SesameWindowed::StateSendingReleaseWindow::SendMessageStreamAvailable(infra::SharedPtr<infra::StreamWriter>&& writer)
    {
        auto& channelAdministration = communication.ChannelFor(channel);
        auto releasedWindow = communication.ReleasedWindow(channel);
        communication.SendingReleaseWindow(channel, releasedWindow);
        infra::DataOutputStream::WithErrorPolicy stream(*writer);
        stream << PacketReleaseWindow(ToReleaseWindowOperation(channel), releasedWindow);
        channelAdministration.controlReleasedWindow = 0;
        channelAdministration.releasedWindow = 0;
    }

    void SesameWindowed::StateSendingReleaseWindow::MessageSent(std::size_t encodedSize)
    {
        communication.ChannelFor(channel).otherAvailableWindow -= encodedSize;
        communication.sending = false;
        communication.nextSendMessageChannel = channel == SesameChannel::red ? SesameChannel::blue : SesameChannel::red;
        communication.SetNextState();
    }
}
