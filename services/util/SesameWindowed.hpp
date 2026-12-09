#ifndef SERVICES_SESAME_WINDOWED_HPP
#define SERVICES_SESAME_WINDOWED_HPP

#include "infra/stream/BoundedDequeInputStream.hpp"
#include "infra/stream/LimitedInputStream.hpp"
#include "infra/util/Aligned.hpp"
#include "infra/util/BoundedDeque.hpp"
#include "infra/util/Endian.hpp"
#include "infra/util/PolymorphicVariant.hpp"
#include "infra/util/SharedOptional.hpp"
#include "services/util/Sesame.hpp"
#include "services/util/Stoppable.hpp"

namespace services
{
    class SesameWindowed
        : public Sesame
        , private SesameEncodedObserver
    {
    private:
        enum class Operation : uint8_t
        {
            init = 1,
            initResponse,
            releaseWindowRed,
            messageRed = 4,
            releaseWindowBlue = 5,
            messageBlue = 6
        };

        struct PacketInit
        {
            explicit PacketInit(uint16_t window);

            Operation operation = Operation::init;
            infra::Aligned<uint8_t, infra::LittleEndian<uint16_t>> window;
        };

        struct PacketInitResponse
        {
            explicit PacketInitResponse(uint16_t window);

            Operation operation = Operation::initResponse;
            infra::Aligned<uint8_t, infra::LittleEndian<uint16_t>> window;
        };

        struct PacketReleaseWindow
        {
            PacketReleaseWindow(Operation operation, uint16_t window);

            Operation operation;
            infra::Aligned<uint8_t, infra::LittleEndian<uint16_t>> window;
        };

    public:
        using Sesame::RequestSendMessage;

        template<std::size_t MaxMessageSize, template<std::size_t> class MessageSize>
        static constexpr std::size_t bufferSizeForMessage = MessageSize<sizeof(Operation) + MaxMessageSize>::size;

        static constexpr std::size_t minimumEncodingOverhead = sizeof(Operation) + 2;
        static constexpr std::size_t receivedMessageHeaderSize = sizeof(uint16_t) + sizeof(uint8_t);

        template<std::size_t MaxMessageSize, uint8_t SplitBuffers>
        static constexpr std::size_t receiveBufferSize = (MaxMessageSize + receivedMessageHeaderSize) * SplitBuffers;

        template<std::size_t MaxMessageSize, uint8_t SplitBuffers = 2>
        struct WithMaxMessageSize;

        SesameWindowed(infra::BoundedDeque<uint8_t>& redReceivedMessage, infra::BoundedDeque<uint8_t>& blueReceivedMessage, uint8_t splitBuffers, SesameEncoded& delegate, SesameInitializer& sesameInitializer = immediatelyGranted);

        // Implementation of Sesame
        void RequestSendMessage(std::size_t size, SesameChannel channel) override;
        std::size_t MaxSendMessageSize() const override;
        void Reset() override;
        void ResetReading() override;

    protected:
        virtual void ReceivedInit(uint16_t newWindow);
        virtual void ReceivedInitResponse(uint16_t newWindow);
        virtual void ReceivedReleaseWindow(SesameChannel channel, uint16_t oldWindow, uint16_t newWindow);
        virtual void ForwardingReceivedMessage(infra::StreamReaderWithRewinding& reader);
        virtual void SendingInit(uint16_t newWindow);
        virtual void SendingInitResponse(uint16_t newWindow);
        virtual void SendingReleaseWindow(SesameChannel channel, uint16_t deltaWindow);
        virtual void SendingMessage(infra::StreamWriter& writer, SesameChannel channel);
        virtual void SettingOperational(SesameChannel channel, std::optional<std::size_t> requestedSize, uint16_t releasedWindow, uint16_t otherWindow);

    private:
        // Implementation of SesameEncodedObserver
        void Initialized() override;
        void SendMessageStreamAvailable(infra::SharedPtr<infra::StreamWriter>&& writer) override;
        void MessageSent(std::size_t encodedSize) override;
        void ReceivedMessage(infra::StreamReaderWithRewinding& reader, std::size_t encodedSize) override;

    private:
        class Channel;

    private:
        void ReceivedInitialize();
        static Operation ToMessageOperation(SesameChannel channel);
        static SesameChannel ToChannel(Operation operation);
        static Operation ToReleaseWindowOperation(SesameChannel channel);
        Channel& ChannelFor(SesameChannel channel);
        const Channel& ChannelFor(SesameChannel channel) const;
        uint16_t ReleasedWindow(SesameChannel channel) const;
        void SaveReceivedMessage(infra::StreamReader& reader, std::size_t encodedSize, Channel& channelAdministration);
        void TryForwardReceivedMessage(Channel& channelAdministration, SesameChannel channel);
        void ForwardReceivedMessage(Channel& channelAdministration, SesameChannel channel, uint16_t encodedSize);
        bool HasReceivingChannels() const;
        std::optional<SesameChannel> RequestedSendMessageChannel() const;
        std::optional<std::size_t> RequestedSendMessageSize(SesameChannel channel) const;
        void ResetRequestedSendMessage(SesameChannel channel);
        void SetNextState();

    private:
        class Channel
        {
        public:
            explicit Channel(infra::BoundedDeque<uint8_t>& receivedMessage);

            void Reset();
            void ResetReading();
            bool Receiving() const;
            bool HasSavedMessages() const;

        public:
            infra::BoundedDeque<uint8_t>& receivedMessage;
            uint16_t currentReceiveMessageSize = 0;
            std::optional<infra::LimitedStreamReaderWithRewinding::WithInput<infra::BoundedDequeInputStreamReader>> currentReceiveMessageReader;
            infra::AccessedBySharedPtr readerAccess;
            uint16_t otherAvailableWindow = 0;
            uint16_t releasedWindow = 0;
            uint16_t controlReleasedWindow = 0;
            std::optional<std::size_t> requestedSendMessageSize;
        };

        class State
        {
        public:
            explicit State(SesameWindowed& communication);
            virtual ~State() = default;

            virtual void Request();
            virtual void RequestSendMessage(std::size_t size);
            virtual void SendMessageStreamAvailable(infra::SharedPtr<infra::StreamWriter>&& writer);
            virtual void MessageSent(std::size_t encodedSize);

        protected:
            SesameWindowed& communication;
        };

        class StateSendingInit
            : public State
        {
        public:
            explicit StateSendingInit(SesameWindowed& communication);

            void Request() override;
            void SendMessageStreamAvailable(infra::SharedPtr<infra::StreamWriter>&& writer) override;
            void MessageSent(std::size_t encodedSize) override;
        };

        class StateSendingInitResponse
            : public State
        {
        public:
            explicit StateSendingInitResponse(SesameWindowed& communication);

            void Request() override;
            void SendMessageStreamAvailable(infra::SharedPtr<infra::StreamWriter>&& writer) override;
            void MessageSent(std::size_t encodedSize) override;
        };

        class StateOperational
            : public State
        {
        public:
            explicit StateOperational(SesameWindowed& communication);

            void RequestSendMessage(std::size_t size) override;
        };

        class StateSendingMessage
            : public State
        {
        public:
            StateSendingMessage(SesameWindowed& communication, SesameChannel channel);

            void Request() override;
            void SendMessageStreamAvailable(infra::SharedPtr<infra::StreamWriter>&& writer) override;
            void MessageSent(std::size_t encodedSize) override;

        private:
            SesameChannel channel;
            std::size_t requestedSize;
        };

        class StateSendingReleaseWindow
            : public State
        {
        public:
            StateSendingReleaseWindow(SesameWindowed& communication, SesameChannel channel);

            void Request() override;
            void SendMessageStreamAvailable(infra::SharedPtr<infra::StreamWriter>&& writer) override;
            void MessageSent(std::size_t encodedSize) override;

        private:
            SesameChannel channel;
        };

    private:
        Channel redChannel;
        Channel blueChannel;
        uint8_t splitBuffers;
        SesameInitializer& sesameInitializer;
        const uint16_t ownBufferSize;
        const uint16_t releaseWindowSize;
        bool initialized{ false };
        bool sentInitResponse{ false };
        uint16_t maxUsableBufferSize{ 0 };
        bool requestingInitialization{ false };
        bool sendInitResponse{ false };
        bool sending{ false };
        SesameChannel requestedSendMessageChannel{ SesameChannel::red };
        SesameChannel nextSendMessageChannel{ SesameChannel::red };
        infra::PolymorphicVariant<State, StateSendingInit, StateSendingInitResponse, StateOperational, StateSendingMessage, StateSendingReleaseWindow> state;
    };

    template<std::size_t MaxMessageSize, uint8_t SplitBuffers>
    struct SesameWindowed::WithMaxMessageSize
        : infra::WithStorage<infra::WithStorage<SesameWindowed, infra::BoundedDeque<uint8_t>::WithMaxSize<receiveBufferSize<MaxMessageSize, SplitBuffers>>>, infra::BoundedDeque<uint8_t>::WithMaxSize<receiveBufferSize<MaxMessageSize, SplitBuffers>>>
    {
        static_assert(SplitBuffers >= 2, "SesameWindowed requires at least 2 receive buffers");

        explicit WithMaxMessageSize(SesameEncoded& delegate, SesameInitializer& sesameInitializer = immediatelyGranted);
    };

    //// Implementation ////

    template<std::size_t MaxMessageSize, uint8_t SplitBuffers>
    SesameWindowed::WithMaxMessageSize<MaxMessageSize, SplitBuffers>::WithMaxMessageSize(SesameEncoded& delegate, SesameInitializer& sesameInitializer)
        : infra::WithStorage<infra::WithStorage<SesameWindowed, infra::BoundedDeque<uint8_t>::WithMaxSize<receiveBufferSize<MaxMessageSize, SplitBuffers>>>, infra::BoundedDeque<uint8_t>::WithMaxSize<receiveBufferSize<MaxMessageSize, SplitBuffers>>>::WithStorage(SplitBuffers, delegate, sesameInitializer)
    {}
}

#endif
