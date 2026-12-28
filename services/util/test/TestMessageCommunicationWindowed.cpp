#include "infra/event/test_helper/EventDispatcherFixture.hpp"
#include "infra/stream/StdVectorInputStream.hpp"
#include "infra/stream/StdVectorOutputStream.hpp"
#include "infra/util/AutoResetFunction.hpp"
#include "infra/util/ConstructBin.hpp"
#include "infra/util/Endian.hpp"
#include "services/util/MessageCommunicationWindowed.hpp"
#include "services/util/test_doubles/MessageCommunicationMock.hpp"
#include "gmock/gmock.h"
#include <deque>

class MessageCommunicationWindowedTest
    : public testing::Test
    , public infra::EventDispatcherFixture
{
public:
    infra::SharedPtr<infra::StreamWriter> EmplaceWriter(const infra::Function<void()>& onAllocatable = []() {})
    {
        sentData.emplace_back();
        writer.OnAllocatable(onAllocatable);
        return writer.Emplace(sentData.back());
    }

    void ReceivedMessage(const std::vector<uint8_t>& data)
    {
        infra::StdVectorInputStreamReader::WithStorage reader(std::in_place, data);
        base.GetObserver().ReceivedMessageOnInterrupt(reader);
    }

    void SendInitRequest(uint16_t availableWindow)
    {
        EXPECT_CALL(observer, Initialized());
        ReceivedMessage(infra::ConstructBin().Value<uint8_t>(1).Value<infra::LittleEndian<uint16_t>>(availableWindow).Vector());
        ExecuteAllActions();
    }

    void SendInitResponse(uint16_t availableWindow)
    {
        EXPECT_CALL(observer, Initialized());
        ReceiveInitResponse(availableWindow);
    }

    void ReceiveInitResponse(uint16_t availableWindow)
    {
        ReceivedMessage(infra::ConstructBin().Value<uint8_t>(2).Value<infra::LittleEndian<uint16_t>>(availableWindow).Vector());
        ExecuteAllActions();
    }

    void SendReleaseWindow(uint16_t availableWindow)
    {
        ReceivedMessage(infra::ConstructBin().Value<uint8_t>(3).Value<infra::LittleEndian<uint16_t>>(availableWindow).Vector());
        ExecuteAllActions();
    }

    void FinishInitialization(uint16_t availableWindow)
    {
        OnSentData(infra::ConstructBin().Value<uint8_t>(1).Value<infra::LittleEndian<uint16_t>>(16).Vector());
        SendInitResponse(availableWindow);
    }

    void FinishInitializationOfStartedSession(uint16_t availableWindow)
    {
        OnSentData(infra::ConstructBin().Value<uint8_t>(1).Value<infra::LittleEndian<uint16_t>>(16).Vector());
        ReceiveInitResponse(availableWindow);
    }

    void ExpectSendInitResponse(uint16_t availableWindow)
    {
        EXPECT_CALL(base, SendMessageStream(3, testing::_)).WillOnce(testing::Invoke([this, availableWindow](uint16_t size, const infra::Function<void(uint16_t size)>& onSent)
            {
                this->onSent = onSent;
                return EmplaceWriter();
            }));
    }

    void ExpectSendMessageStream(uint16_t size)
    {
        EXPECT_CALL(base, SendMessageStream(size, testing::_)).WillOnce(testing::Invoke([this](uint16_t size, const infra::Function<void(uint16_t size)>& onSent)
            {
                this->onSent = onSent;
                return EmplaceWriter();
            }));
    }

    void OnSentData(const std::vector<uint8_t>& expected)
    {
        this->onSent(static_cast<uint16_t>(expected.size() - 1));
        EXPECT_EQ(expected, sentData.front());
        sentData.pop_front();
    }

    void OnSentInitResponse(uint16_t availableWindow)
    {
        this->onSent(3);
        EXPECT_EQ(infra::ConstructBin().Value<uint8_t>(2).Value<infra::LittleEndian<uint16_t>>(availableWindow).Vector(), sentData.front());
        sentData.pop_front();
    }

    void ExpectSendMessageStreamAvailable(const std::vector<uint8_t>& data)
    {
        EXPECT_CALL(observer, SendMessageStreamAvailable(testing::_)).WillOnce(testing::Invoke([data](infra::SharedPtr<infra::StreamWriter>&& writer)
            {
                infra::DataOutputStream::WithErrorPolicy stream(*writer);
                stream << infra::MakeRange(data);
            }));
    }

    void ExpectReceivedMessage(const std::vector<uint8_t>& expected)
    {
        EXPECT_CALL(observer, ReceivedMessage(testing::_)).WillOnce(testing::Invoke([expected](infra::SharedPtr<infra::StreamReaderWithRewinding>&& reader)
            {
                infra::DataInputStream::WithErrorPolicy stream(*reader);
                std::vector<uint8_t> data(stream.Available(), 0);
                stream >> infra::MakeRange(data);

                EXPECT_EQ(expected, data);
            }));
    }

    void ExpectSendReleaseWindow(uint16_t releasedSize)
    {
        EXPECT_CALL(base, SendMessageStream(3, testing::_)).WillOnce(testing::Invoke([this, releasedSize](uint16_t size, const infra::Function<void(uint16_t size)>& onSent)
            {
                this->onSent = onSent;
                return EmplaceWriter([this, releasedSize]()
                    {
                        this->onSent(3);
                        EXPECT_EQ(infra::ConstructBin().Value<uint8_t>(3).Value<infra::LittleEndian<uint16_t>>(releasedSize).Vector(), sentData.front());
                        sentData.pop_front();
                    });
            }));
    }

    testing::StrictMock<services::MessageCommunicationReceiveOnInterruptMock> base;
    std::deque<std::vector<uint8_t>> sentData;
    infra::NotifyingSharedOptional<infra::StdVectorOutputStreamWriter> writer;
    infra::AutoResetFunction<void(uint16_t size)> onSent;
    infra::Execute execute{ [this]()
        {
            ExpectSendMessageStream(3);
        } };
    services::MessageCommunicationWindowed::WithReceiveBuffer<12> communication{ base };
    testing::StrictMock<services::MessageCommunicationObserverMock> observer{ communication };
};

TEST_F(MessageCommunicationWindowedTest, construction)
{
    FinishInitialization(4);
    EXPECT_CALL(base, MaxSendMessageSize()).WillOnce(testing::Return(20));
    EXPECT_EQ(19, communication.MaxSendMessageSize());
}

TEST_F(MessageCommunicationWindowedTest, send_message_after_initialized)
{
    FinishInitialization(6);

    ExpectSendMessageStream(5);
    ExpectSendMessageStreamAvailable({ 1, 2, 3, 4 });

    communication.RequestSendMessage(4);
    OnSentData(infra::ConstructBin().Value<uint8_t>(4)({ 1, 2, 3, 4 }).Vector());
}

TEST_F(MessageCommunicationWindowedTest, message_waits_until_window_is_freed)
{
    FinishInitialization(2);

    communication.RequestSendMessage(4);

    ExpectSendMessageStream(5);
    ExpectSendMessageStreamAvailable({ 1, 2, 3, 4 });
    SendReleaseWindow(4);

    OnSentData(infra::ConstructBin().Value<uint8_t>(4)({ 1, 2, 3, 4 }).Vector());
}

TEST_F(MessageCommunicationWindowedTest, send_message_while_initializing_waits_for_initialized)
{
    communication.RequestSendMessage(4);

    ExpectSendMessageStream(5);
    ExpectSendMessageStreamAvailable({ 1, 2, 3, 4 });

    FinishInitialization(6);

    OnSentData(infra::ConstructBin().Value<uint8_t>(4)({ 1, 2, 3, 4 }).Vector());
}

TEST_F(MessageCommunicationWindowedTest, request_sending_new_message_while_previous_is_still_processing)
{
    FinishInitialization(12);

    ExpectSendMessageStream(5);
    ExpectSendMessageStreamAvailable({ 1, 2, 3, 4 });

    communication.RequestSendMessage(4);

    communication.RequestSendMessage(2);

    ExpectSendMessageStream(3);
    ExpectSendMessageStreamAvailable({ 5, 6 });

    OnSentData(infra::ConstructBin().Value<uint8_t>(4)({ 1, 2, 3, 4 }).Vector());

    OnSentData(infra::ConstructBin().Value<uint8_t>(4)({ 5, 6 }).Vector());
}

TEST_F(MessageCommunicationWindowedTest, receive_message_after_initialized)
{
    FinishInitialization(6);

    ReceivedMessage(infra::ConstructBin().Value<uint8_t>(4)("abcd").Vector());

    ExpectReceivedMessage(infra::ConstructBin()("abcd").Vector());
    ExpectSendReleaseWindow(6);
    ExecuteAllActions();
}

TEST_F(MessageCommunicationWindowedTest, received_message_before_initialized_is_discarded)
{
    ReceivedMessage(infra::ConstructBin().Value<uint8_t>(4)("abcd").Vector());

    FinishInitialization(6);

    ExecuteAllActions();
}

TEST_F(MessageCommunicationWindowedTest, received_release_window_before_initialized_is_discarded)
{
    communication.RequestSendMessage(4);
    SendReleaseWindow(6);

    OnSentData(infra::ConstructBin().Value<uint8_t>(1).Value<infra::LittleEndian<uint16_t>>(16).Vector());

    ExpectSendMessageStream(5);
    ExpectSendMessageStreamAvailable({ 1, 2, 3, 4 });
    SendInitResponse(6);
}

TEST_F(MessageCommunicationWindowedTest, handle_init_request_after_initialization)
{
    FinishInitialization(4);

    ExpectSendInitResponse(16);
    SendInitRequest(4);
    OnSentInitResponse(16);
}

TEST_F(MessageCommunicationWindowedTest, message_received_before_init_request_is_discarded)
{
    FinishInitialization(12);

    ReceivedMessage(infra::ConstructBin().Value<uint8_t>(4)("ab").Vector());
    ReceivedMessage(infra::ConstructBin().Value<uint8_t>(4)("cd").Vector());

    ExpectSendInitResponse(16);
    SendInitRequest(4);
    OnSentInitResponse(16);
}

TEST_F(MessageCommunicationWindowedTest, message_received_before_init_request_is_discarded_when_observer_releases_received_message_on_initialized)
{
    FinishInitialization(12);

    infra::SharedPtr<infra::StreamReaderWithRewinding> heldMessage;
    EXPECT_CALL(observer, ReceivedMessage(testing::_)).WillOnce(testing::Invoke([&heldMessage](infra::SharedPtr<infra::StreamReaderWithRewinding>&& reader)
        {
            heldMessage = std::move(reader);
        }));
    ReceivedMessage(infra::ConstructBin().Value<uint8_t>(4)("ab").Vector());
    ExecuteAllActions();
    ReceivedMessage(infra::ConstructBin().Value<uint8_t>(4)("cd").Vector());

    EXPECT_CALL(observer, Initialized()).WillOnce(testing::Invoke([&heldMessage]()
        {
            heldMessage = nullptr;
        }));
    ExpectSendInitResponse(16);
    ReceivedMessage(infra::ConstructBin().Value<uint8_t>(1).Value<infra::LittleEndian<uint16_t>>(4).Vector());
    ExecuteAllActions();
    OnSentInitResponse(16);
}

TEST_F(MessageCommunicationWindowedTest, message_received_before_init_request_is_discarded_when_observer_releases_received_message_after_initialized)
{
    FinishInitialization(12);

    infra::SharedPtr<infra::StreamReaderWithRewinding> heldMessage;
    EXPECT_CALL(observer, ReceivedMessage(testing::_)).WillOnce(testing::Invoke([&heldMessage](infra::SharedPtr<infra::StreamReaderWithRewinding>&& reader)
        {
            heldMessage = std::move(reader);
        }));
    ReceivedMessage(infra::ConstructBin().Value<uint8_t>(4)("ab").Vector());
    ExecuteAllActions();

    ReceivedMessage(infra::ConstructBin().Value<uint8_t>(4)("cd").Vector());
    SendInitRequest(4);

    ExpectSendInitResponse(16);
    heldMessage = nullptr;
    ExecuteAllActions();
    OnSentInitResponse(16);
}

TEST_F(MessageCommunicationWindowedTest, message_discarded_on_init_request_is_not_added_to_released_window)
{
    FinishInitialization(12);

    infra::SharedPtr<infra::StreamReaderWithRewinding> heldMessage;
    EXPECT_CALL(observer, ReceivedMessage(testing::_)).WillOnce(testing::Invoke([&heldMessage](infra::SharedPtr<infra::StreamReaderWithRewinding>&& reader)
        {
            heldMessage = std::move(reader);
        }));
    ReceivedMessage(infra::ConstructBin().Value<uint8_t>(4)("ab").Vector());
    ExecuteAllActions();
    ReceivedMessage(infra::ConstructBin().Value<uint8_t>(4)("cd").Vector());
    ReceivedMessage(infra::ConstructBin().Value<uint8_t>(1).Value<infra::LittleEndian<uint16_t>>(4).Vector());
    heldMessage = nullptr;

    EXPECT_CALL(observer, Initialized());
    ExpectSendInitResponse(16);
    ExecuteAllActions();
    OnSentInitResponse(16);

    ReceivedMessage(infra::ConstructBin().Value<uint8_t>(4)("ef").Vector());

    ExpectReceivedMessage(infra::ConstructBin()("ef").Vector());
    ExpectSendReleaseWindow(4);
    ExecuteAllActions();
}

TEST_F(MessageCommunicationWindowedTest, message_received_after_init_request_is_received)
{
    EXPECT_CALL(observer, Initialized());
    ReceivedMessage(infra::ConstructBin().Value<uint8_t>(1).Value<infra::LittleEndian<uint16_t>>(4).Vector());
    ReceivedMessage(infra::ConstructBin().Value<uint8_t>(2).Value<infra::LittleEndian<uint16_t>>(4).Vector());
    ReceivedMessage(infra::ConstructBin().Value<uint8_t>(4)("ef").Vector());

    ExpectReceivedMessage(infra::ConstructBin()("ef").Vector());
    ExecuteAllActions();

    ExpectSendInitResponse(16);
    OnSentData(infra::ConstructBin().Value<uint8_t>(1).Value<infra::LittleEndian<uint16_t>>(16).Vector());
    OnSentInitResponse(16);
}

TEST_F(MessageCommunicationWindowedTest, message_received_after_second_init_request_is_received_once_after_both_are_initialized)
{
    FinishInitialization(12);

    infra::SharedPtr<infra::StreamReaderWithRewinding> heldMessage;
    EXPECT_CALL(observer, ReceivedMessage(testing::_)).WillOnce(testing::Invoke([&heldMessage](infra::SharedPtr<infra::StreamReaderWithRewinding>&& reader)
        {
            heldMessage = std::move(reader);
        }));
    ReceivedMessage(infra::ConstructBin().Value<uint8_t>(4)("ab").Vector());
    ExecuteAllActions();

    ReceivedMessage(infra::ConstructBin().Value<uint8_t>(4)("cd").Vector());
    ReceivedMessage(infra::ConstructBin().Value<uint8_t>(1).Value<infra::LittleEndian<uint16_t>>(4).Vector());
    heldMessage = nullptr;
    ReceivedMessage(infra::ConstructBin().Value<uint8_t>(1).Value<infra::LittleEndian<uint16_t>>(4).Vector());
    ReceivedMessage(infra::ConstructBin().Value<uint8_t>(4)("ef").Vector());

    testing::InSequence sequence;
    EXPECT_CALL(observer, Initialized()).Times(2);
    ExpectReceivedMessage(infra::ConstructBin()("ef").Vector());
    ExpectSendInitResponse(16);
    ExecuteAllActions();
    OnSentInitResponse(16);
}

TEST_F(MessageCommunicationWindowedTest, received_init_request_while_sending_message_finishes_message_then_sends_init_response)
{
    // build
    FinishInitialization(12);

    ExpectSendMessageStream(5);
    ExpectSendMessageStreamAvailable({ 1, 2, 3, 4 });

    communication.RequestSendMessage(4);

    // operate
    SendInitRequest(4);

    ExpectSendInitResponse(16);
    OnSentData(infra::ConstructBin().Value<uint8_t>(4)({ 1, 2, 3, 4 }).Vector());
    OnSentInitResponse(16);
}

TEST_F(MessageCommunicationWindowedTest, increase_window_while_sending)
{
    // build
    FinishInitialization(6);

    ExpectSendMessageStream(5);
    ExpectSendMessageStreamAvailable({ 1, 2, 3, 4 });

    communication.RequestSendMessage(4);

    // operate
    SendReleaseWindow(4);

    OnSentData(infra::ConstructBin().Value<uint8_t>(4)({ 1, 2, 3, 4 }).Vector());

    // Send a new message that uses the newly announced window
    ExpectSendMessageStream(3);
    ExpectSendMessageStreamAvailable({ 5, 6 });
    communication.RequestSendMessage(2);
    OnSentData(infra::ConstructBin().Value<uint8_t>(4)({ 5, 6 }).Vector());
}

TEST_F(MessageCommunicationWindowedTest, init_response_while_sending)
{
    // build
    FinishInitialization(6);

    ExpectSendMessageStream(5);
    ExpectSendMessageStreamAvailable({ 1, 2, 3, 4 });

    communication.RequestSendMessage(4);

    // operate
    ReceiveInitResponse(4);

    OnSentData(infra::ConstructBin().Value<uint8_t>(4)({ 1, 2, 3, 4 }).Vector());

    // Send a new message that uses the newly announced window
    ExpectSendMessageStream(3);
    ExpectSendMessageStreamAvailable({ 5, 6 });
    communication.RequestSendMessage(2);
    OnSentData(infra::ConstructBin().Value<uint8_t>(4)({ 5, 6 }).Vector());
}

TEST_F(MessageCommunicationWindowedTest, received_init_request_while_sending_init)
{
    SendInitRequest(4);

    ExpectSendInitResponse(16);
    FinishInitializationOfStartedSession(12);

    OnSentInitResponse(16);
}

TEST_F(MessageCommunicationWindowedTest, init_response_after_init_request_applies_window_without_initializing_again)
{
    SendInitRequest(4);

    ExpectSendInitResponse(16);
    FinishInitializationOfStartedSession(6);
    OnSentInitResponse(16);

    ExpectSendMessageStream(5);
    ExpectSendMessageStreamAvailable({ 1, 2, 3, 4 });
    communication.RequestSendMessage(4);
    OnSentData(infra::ConstructBin().Value<uint8_t>(4)({ 1, 2, 3, 4 }).Vector());
}

TEST_F(MessageCommunicationWindowedTest, init_response_while_sending_init_is_ignored)
{
    SendInitResponse(4);

    FinishInitializationOfStartedSession(12);
}

TEST_F(MessageCommunicationWindowedTest, release_window_while_sending_init_is_ignored)
{
    SendReleaseWindow(4);

    FinishInitialization(12);
}

TEST_F(MessageCommunicationWindowedTest, requesting_message_while_sending_init_response)
{
    // build
    SendInitRequest(4);

    ExpectSendInitResponse(16);
    FinishInitializationOfStartedSession(12);

    // operate
    communication.RequestSendMessage(4);

    ExpectSendMessageStream(5);
    ExpectSendMessageStreamAvailable({ 1, 2, 3, 4 });

    OnSentInitResponse(16);

    OnSentData(infra::ConstructBin().Value<uint8_t>(4)({ 1, 2, 3, 4 }).Vector());
}

TEST_F(MessageCommunicationWindowedTest, init_request_while_sending_init_response_results_in_new_init_response)
{
    // build
    SendInitRequest(4);

    ExpectSendInitResponse(16);
    FinishInitializationOfStartedSession(12);

    // operate
    SendInitRequest(4);

    ExpectSendInitResponse(16);
    OnSentInitResponse(16);

    OnSentInitResponse(16);
}

TEST_F(MessageCommunicationWindowedTest, release_window_while_sending_init_response_is_ignored)
{
    // build
    SendInitRequest(4);

    ExpectSendInitResponse(16);
    FinishInitializationOfStartedSession(12);

    // operate
    SendReleaseWindow(4);

    OnSentInitResponse(16);
}
