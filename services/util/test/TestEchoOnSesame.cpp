#include "infra/event/test_helper/EventDispatcherWithWeakPtrFixture.hpp"
#include "infra/stream/ByteInputStream.hpp"
#include "infra/stream/ByteOutputStream.hpp"
#include "infra/stream/LimitedOutputStream.hpp"
#include "infra/util/ConstructBin.hpp"
#include "infra/util/SharedOptional.hpp"
#include "protobuf/echo/test_doubles/EchoMock.hpp"
#include "protobuf/echo/test_doubles/ServiceStub.hpp"
#include "services/util/EchoOnSesame.hpp"
#include "services/util/test_doubles/SesameMock.hpp"
#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include <array>
#include <optional>
#include <utility>

namespace services
{
    class MethodSerializerMock
        : public MethodSerializer
    {
    public:
        MOCK_METHOD(bool, Serialize, (infra::SharedPtr<infra::StreamWriter> && writer), (override));
    };
}

class TestService2Mock
    : public services::Service
{
public:
    explicit TestService2Mock(services::Echo& echo)
        : Service(echo)
    {}

    bool AcceptsService(uint32_t id) const override
    {
        return id == serviceId;
    }

    MOCK_METHOD(void, NoParameter, (), ());

protected:
    infra::SharedPtr<services::MethodDeserializer> StartMethod(uint32_t serviceId, uint32_t methodId, uint32_t size, const services::EchoErrorPolicy& errorPolicy) override
    {
        if (methodId == idNoParameter)
            return Rpc().SerializerFactory(Channel()).MakeDeserializer<services::EmptyMessage>(infra::Function<void()>([this]()
                {
                    NoParameter();
                }));

        errorPolicy.MethodNotFound(serviceId, methodId);
        return Rpc().SerializerFactory(Channel()).MakeDummyDeserializer(Rpc(), Channel());
    }

private:
    static constexpr uint32_t serviceId = 2;
    static constexpr uint32_t idNoParameter = 1;
};

namespace
{
    const std::array<services::EchoChannelRoute, 1> serviceStubOnBlue{ { { services::ServiceStub::serviceId, services::EchoChannel::blue } } };
    const services::EchoChannelRoutingTable serviceStubOnBlueRouting{ infra::MakeRange(serviceStubOnBlue) };
}

class EchoOnSesameFixture
    : public testing::Test
    , public infra::EventDispatcherWithWeakPtrFixture
{
public:
    explicit EchoOnSesameFixture(const services::EchoChannelRouting& routing)
        : echo{ sesame, serializerFactory, blueSerializerFactory, routing, errorPolicy }
    {}

    void ReceiveMessage(infra::ConstByteRange data)
    {
        sesame.GetObserver().ReceivedMessage(reader.Emplace(data));
    }

    void ReceiveMessageOnChannel(infra::ConstByteRange data, services::SesameChannel channel)
    {
        sesame.GetObserver().ReceivedMessage(reader.Emplace(data), channel);
    }

    services::MethodSerializerFactory::ForServices<services::ServiceStub>::AndProxies<services::ServiceStubProxy> serializerFactory;
    services::MethodSerializerFactory::ForServices<services::ServiceStub>::AndProxies<services::ServiceStubProxy> blueSerializerFactory;
    testing::StrictMock<services::EchoErrorPolicyMock> errorPolicy;
    testing::StrictMock<services::SesameMock> sesame;
    services::EchoOnSesame echo;

    services::ServiceStubProxy serviceProxy{ echo };
    testing::StrictMock<services::ServiceStub> service{ echo };

    infra::SharedOptional<testing::StrictMock<services::MethodSerializerMock>> serializer;
    infra::SharedOptional<infra::ByteInputStreamReader> reader;
    infra::SharedOptional<infra::ByteInputStreamReader> blueReader;
};

class EchoOnSesameTest
    : public EchoOnSesameFixture
{
public:
    EchoOnSesameTest()
        : EchoOnSesameFixture{ services::echoChannelRoutingAllRed }
    {}
};

class EchoOnSesameBlueTest
    : public EchoOnSesameFixture
{
public:
    EchoOnSesameBlueTest()
        : EchoOnSesameFixture{ serviceStubOnBlueRouting }
    {}
};

TEST_F(EchoOnSesameTest, invoke_service_proxy_method)
{
    EXPECT_CALL(sesame, ResetReading());
    sesame.GetObserver().Initialized();

    EXPECT_CALL(sesame, MaxSendMessageSize()).WillOnce(testing::Return(1000));
    EXPECT_CALL(sesame, RequestSendMessage(98, services::SesameChannel::red));
    serviceProxy.RequestSend([this]()
        {
            serviceProxy.Method(5);
        });

    infra::ByteOutputStreamWriter::WithStorage<128> writer;
    sesame.GetObserver().SendMessageStreamAvailable(infra::UnOwnedSharedPtr(writer));
    EXPECT_EQ((std::vector<uint8_t>{ 1, (1 << 3) | 2, 2, 8, 5 }), (std::vector<uint8_t>(writer.Processed().begin(), writer.Processed().end())));
}

TEST_F(EchoOnSesameBlueTest, invoke_service_proxy_method_on_blue_channel_when_mapped)
{
    EXPECT_CALL(sesame, ResetReading());
    sesame.GetObserver().Initialized();

    EXPECT_CALL(sesame, MaxSendMessageSize()).WillOnce(testing::Return(1000));
    EXPECT_CALL(sesame, RequestSendMessage(98, services::SesameChannel::blue));
    serviceProxy.RequestSend([this]()
        {
            serviceProxy.Method(5);
        });

    infra::ByteOutputStreamWriter::WithStorage<128> writer;
    sesame.GetObserver().SendMessageStreamAvailable(infra::UnOwnedSharedPtr(writer), services::SesameChannel::blue);
    EXPECT_THAT(std::vector<uint8_t>(writer.Processed().begin(), writer.Processed().end()), testing::ElementsAreArray(std::vector<uint8_t>{ 1, (1 << 3) | 2, 2, 8, 5 }));
}

TEST_F(EchoOnSesameTest, invoke_service_proxy_method_is_split_over_two_packets)
{
    EXPECT_CALL(sesame, ResetReading());
    sesame.GetObserver().Initialized();

    EXPECT_CALL(sesame, MaxSendMessageSize()).WillOnce(testing::Return(4)).WillOnce(testing::Return(10000));
    EXPECT_CALL(sesame, RequestSendMessage(4, services::SesameChannel::red));
    serviceProxy.RequestSend([this]()
        {
            serviceProxy.Method(5);
        });

    EXPECT_CALL(sesame, RequestSendMessage(94, services::SesameChannel::red));
    infra::ByteOutputStreamWriter::WithStorage<128> writer;
    infra::LimitedStreamWriter limitedWriter(writer, 4);
    sesame.GetObserver().SendMessageStreamAvailable(infra::UnOwnedSharedPtr(limitedWriter));
    sesame.GetObserver().SendMessageStreamAvailable(infra::UnOwnedSharedPtr(writer));
    EXPECT_EQ((std::vector<uint8_t>{ 1, (1 << 3) | 2, 2, 8, 5 }), (std::vector<uint8_t>(writer.Processed().begin(), writer.Processed().end())));
}

TEST_F(EchoOnSesameTest, invoke_service_proxy_method_without_parameters)
{
    EXPECT_CALL(sesame, ResetReading());
    sesame.GetObserver().Initialized();

    EXPECT_CALL(sesame, MaxSendMessageSize()).WillOnce(testing::Return(1000));
    EXPECT_CALL(sesame, RequestSendMessage(98, services::SesameChannel::red));
    serviceProxy.RequestSend([this]()
        {
            serviceProxy.MethodNoParameter();
        });

    infra::ByteOutputStreamWriter::WithStorage<128> writer;
    sesame.GetObserver().SendMessageStreamAvailable(infra::UnOwnedSharedPtr(writer));
    EXPECT_EQ((std::vector<uint8_t>{ 1, (3 << 3) | 2, 0 }), (std::vector<uint8_t>(writer.Processed().begin(), writer.Processed().end())));
}

TEST_F(EchoOnSesameTest, RequestSendMessage_is_delayed_until_Initialized)
{
    serviceProxy.RequestSend([this]()
        {
            serviceProxy.MethodNoParameter();
        });

    EXPECT_CALL(sesame, MaxSendMessageSize()).WillOnce(testing::Return(1000));
    EXPECT_CALL(sesame, RequestSendMessage(98, services::SesameChannel::red));
    EXPECT_CALL(sesame, ResetReading());
    sesame.GetObserver().Initialized();
}

TEST_F(EchoOnSesameTest, partial_message_is_discarded_after_Initialize)
{
    EXPECT_CALL(sesame, ResetReading());
    sesame.GetObserver().Initialized();

    EXPECT_CALL(sesame, MaxSendMessageSize()).WillRepeatedly(testing::Return(4));
    EXPECT_CALL(sesame, RequestSendMessage(4, services::SesameChannel::red));
    serviceProxy.RequestSend([this]()
        {
            serviceProxy.Method(5);
        });

    EXPECT_CALL(sesame, RequestSendMessage(4, services::SesameChannel::red));
    infra::ByteOutputStreamWriter::WithStorage<128> writer;
    infra::LimitedStreamWriter limitedWriter(writer, 4);
    sesame.GetObserver().SendMessageStreamAvailable(infra::UnOwnedSharedPtr(limitedWriter));

    EXPECT_CALL(sesame, ResetReading());
    sesame.GetObserver().Initialized();

    sesame.GetObserver().SendMessageStreamAvailable(infra::UnOwnedSharedPtr(writer));
    EXPECT_EQ((std::vector<uint8_t>{ 1, (1 << 3) | 2, 2, 8 }), (std::vector<uint8_t>(writer.Processed().begin(), writer.Processed().end())));
}

TEST_F(EchoOnSesameTest, service_method_is_invoked)
{
    EXPECT_CALL(service, Method(5)).WillOnce(testing::Invoke([this]()
        {
            service.MethodDone();
        }));
    ReceiveMessage(infra::ConstructBin()({ 1, (1 << 3) | 2, 2, 8, 5 }).Range());
}

TEST_F(EchoOnSesameBlueTest, service_method_is_invoked_only_on_configured_channel)
{
    EXPECT_CALL(service, Method(5)).WillOnce(testing::Invoke([this]()
        {
            service.MethodDone();
        }));
    ReceiveMessageOnChannel(infra::ConstructBin()({ 1, (1 << 3) | 2, 2, 8, 5 }).Range(), services::SesameChannel::red);
    ReceiveMessageOnChannel(infra::ConstructBin()({ 1, (1 << 3) | 2, 2, 8, 5 }).Range(), services::SesameChannel::blue);
}

TEST_F(EchoOnSesameBlueTest, red_channel_congestion_does_not_block_blue_channel_receive_and_later_recovers)
{
    EXPECT_CALL(sesame, ResetReading());
    sesame.GetObserver().Initialized();

    EXPECT_CALL(sesame, MaxSendMessageSize()).WillOnce(testing::Return(1000));
    services::ServiceStubProxy redServiceProxy{ echo, services::EchoChannel::red };
    EXPECT_CALL(sesame, RequestSendMessage(98, services::SesameChannel::red));
    redServiceProxy.RequestSend([&redServiceProxy]()
        {
            redServiceProxy.Method(6);
        });

    EXPECT_CALL(service, Method(5)).WillOnce(testing::Invoke([this]()
        {
            service.MethodDone();
        }));
    ReceiveMessageOnChannel(infra::ConstructBin()({ 1, (1 << 3) | 2, 2, 8, 5 }).Range(), services::SesameChannel::blue);

    infra::ByteOutputStreamWriter::WithStorage<128> writer;
    sesame.GetObserver().SendMessageStreamAvailable(infra::UnOwnedSharedPtr(writer), services::SesameChannel::red);
    EXPECT_THAT(std::vector<uint8_t>(writer.Processed().begin(), writer.Processed().end()), testing::ElementsAreArray(std::vector<uint8_t>{ 1, (1 << 3) | 2, 2, 8, 6 }));
}

TEST_F(EchoOnSesameTest, service_method_bytes_is_invoked)
{
    EXPECT_CALL(service, MethodBytes(testing::_)).WillOnce(testing::Invoke([this](const infra::BoundedVector<uint8_t>& v)
        {
            const infra::BoundedVector<uint8_t>::WithMaxSize<4> bytes{ { 1, 2, 3, 4 } };
            EXPECT_EQ(bytes, v);
            service.MethodDone();
        }));
    ReceiveMessage(infra::ConstructBin()({ 1, (4 << 3) | 2, 6, 10, 4, 1, 2, 3, 4 }).Range());
}

TEST_F(EchoOnSesameTest, split_service_method_bytes_is_invoked)
{
    EXPECT_CALL(service, MethodBytes(testing::_)).WillOnce(testing::Invoke([this](const infra::BoundedVector<uint8_t>& v)
        {
            const infra::BoundedVector<uint8_t>::WithMaxSize<4> bytes{ { 1, 2, 3, 4 } };
            EXPECT_EQ(bytes, v);
            service.MethodDone();
        }));
    ReceiveMessage(infra::ConstructBin()({ 1, (4 << 3) | 2, 6, 10, 4, 1, 2 }).Range());
    ReceiveMessage(infra::ConstructBin()({ 3, 4 }).Range());
}

TEST_F(EchoOnSesameBlueTest, split_blue_service_method_bytes_is_invoked)
{
    EXPECT_CALL(service, MethodBytes(testing::_)).WillOnce(testing::Invoke([this](const infra::BoundedVector<uint8_t>& v)
        {
            const infra::BoundedVector<uint8_t>::WithMaxSize<4> bytes{ { 1, 2, 3, 4 } };
            EXPECT_THAT(v, testing::Eq(bytes));
            service.MethodDone();
        }));
    ReceiveMessageOnChannel(infra::ConstructBin()({ 1, (4 << 3) | 2, 6, 10, 4, 1, 2 }).Range(), services::SesameChannel::blue);
    ReceiveMessageOnChannel(infra::ConstructBin()({ 3, 4 }).Range(), services::SesameChannel::blue);
}

TEST_F(EchoOnSesameBlueTest, incomplete_blue_message_does_not_block_red_message)
{
    testing::StrictMock<TestService2Mock> redService{ echo };
    const std::array<uint8_t, 7> blueFirstPart{ 1, (4 << 3) | 2, 6, 10, 4, 1, 2 };
    const std::array<uint8_t, 2> blueLastPart{ 3, 4 };

    testing::InSequence sequence;
    EXPECT_CALL(redService, NoParameter()).WillOnce(testing::Invoke([&redService]()
        {
            redService.MethodDone();
        }));
    EXPECT_CALL(service, MethodBytes(testing::_)).WillOnce(testing::Invoke([this](const infra::BoundedVector<uint8_t>& v)
        {
            const infra::BoundedVector<uint8_t>::WithMaxSize<4> bytes{ { 1, 2, 3, 4 } };
            EXPECT_THAT(v, testing::Eq(bytes));
            service.MethodDone();
        }));

    sesame.GetObserver().ReceivedMessage(blueReader.Emplace(infra::MakeRange(blueFirstPart)), services::SesameChannel::blue);
    const std::array<uint8_t, 3> redMessage{ 2, 10, 0 };
    sesame.GetObserver().ReceivedMessage(reader.Emplace(infra::MakeRange(redMessage)), services::SesameChannel::red);
    sesame.GetObserver().ReceivedMessage(blueReader.Emplace(infra::MakeRange(blueLastPart)), services::SesameChannel::blue);
}

TEST_F(EchoOnSesameTest, service_method_without_parameter_is_invoked)
{
    EXPECT_CALL(service, MethodNoParameter()).WillOnce(testing::Invoke([this]()
        {
            service.MethodDone();
        }));
    ReceiveMessage(infra::ConstructBin()({ 1, (3 << 3) | 2, 0 }).Range());
}

TEST_F(EchoOnSesameTest, two_service_methods_are_invoked_in_one_receive)
{
    EXPECT_CALL(service, Method(5)).WillOnce(testing::Invoke([this]()
        {
            service.MethodDone();
        }));
    EXPECT_CALL(service, Method(6)).WillOnce(testing::Invoke([this]()
        {
            service.MethodDone();
        }));
    ReceiveMessage(infra::ConstructBin()({ 1, (1 << 3) | 2, 2, 8, 5, 1, (1 << 3) | 2, 2, 8, 6 }).Range());
}

TEST_F(EchoOnSesameTest, MessageFormatError_is_reported_when_message_is_not_a_LengthDelimited)
{
    EXPECT_CALL(errorPolicy, MessageFormatError(testing::StrEq("Format failed or contents not PartialProtoLengthDelimited")));
    ReceiveMessage(infra::ConstructBin()({ 1, 0, 2 }).Range());
}

TEST_F(EchoOnSesameTest, MessageFormatError_is_reported_when_message_is_of_unknown_type)
{
    EXPECT_CALL(errorPolicy, MessageFormatError(testing::StrEq("Format failed or contents not PartialProtoLengthDelimited")));
    ReceiveMessage(infra::ConstructBin()({ 1, 6 }).Range());
}

TEST_F(EchoOnSesameTest, MessageFormatError_is_reported_when_parameter_in_message_is_of_incorrect_type)
{
    EXPECT_CALL(errorPolicy, MessageFormatError(testing::StrEq("Deserializer failed")));
    ReceiveMessage(infra::ConstructBin()({ 1, 10, 5, 13, 5, 0, 0, 0 }).Range());
}

TEST_F(EchoOnSesameTest, ServiceNotFound_is_reported)
{
    EXPECT_CALL(errorPolicy, ServiceNotFound(2));
    ReceiveMessage(infra::ConstructBin()({ 2, 10, 2, 8, 5 }).Range());
}

TEST_F(EchoOnSesameTest, MethodNotFound_is_reported)
{
    EXPECT_CALL(errorPolicy, MethodNotFound(1, 2));
    ReceiveMessage(infra::ConstructBin()({ 1, 18, 2, 8, 5 }).Range());
}

TEST_F(EchoOnSesameTest, Reset_is_forwarded)
{
    EXPECT_CALL(sesame, ResetReading());
    EXPECT_CALL(sesame, Reset());
    echo.Reset();
}

TEST_F(EchoOnSesameTest, Reset_releases_reader)
{
    EXPECT_CALL(service, Method(5));

    ReceiveMessage(infra::ConstructBin()({ 1, 10, 2, 8, 5, 1, 10 }).Range());

    ASSERT_FALSE(reader.Allocatable());

    EXPECT_CALL(sesame, ResetReading());
    EXPECT_CALL(sesame, Reset());
    echo.Reset();

    EXPECT_TRUE(reader.Allocatable());
}

TEST_F(EchoOnSesameTest, Reset_drops_messages_received_during_reset)
{
    const std::array<uint8_t, 3> message{ 1, (3 << 3) | 2, 0 };
    EXPECT_CALL(sesame, ResetReading());
    EXPECT_CALL(sesame, Reset()).WillOnce(testing::Invoke([this, &message]()
        {
            sesame.GetObserver().ReceivedMessage(reader.Emplace(infra::MakeRange(message)), services::SesameChannel::red);
        }));

    echo.Reset();

    EXPECT_CALL(sesame, ResetReading());
    sesame.GetObserver().Initialized();
    EXPECT_CALL(service, MethodNoParameter()).WillOnce(testing::Invoke([this]()
        {
            service.MethodDone();
        }));
    ReceiveMessageOnChannel(infra::MakeRange(message), services::SesameChannel::red);
}

TEST_F(EchoOnSesameTest, Reset_forgets_send_requests)
{
    serviceProxy.RequestSend([this]()
        {
            serviceProxy.MethodNoParameter();
        });

    EXPECT_CALL(sesame, ResetReading());
    EXPECT_CALL(sesame, Reset());
    echo.Reset();
    EXPECT_CALL(sesame, ResetReading());
    sesame.GetObserver().Initialized();

    EXPECT_CALL(sesame, MaxSendMessageSize()).WillOnce(testing::Return(1000));
    EXPECT_CALL(sesame, RequestSendMessage(98, services::SesameChannel::red));
    serviceProxy.RequestSend([this]()
        {
            serviceProxy.Method(5);
        });

    infra::ByteOutputStreamWriter::WithStorage<128> writer;
    sesame.GetObserver().SendMessageStreamAvailable(infra::UnOwnedSharedPtr(writer));
    EXPECT_EQ((std::vector<uint8_t>{ 1, (1 << 3) | 2, 2, 8, 5 }), (std::vector<uint8_t>(writer.Processed().begin(), writer.Processed().end())));
}

TEST_F(EchoOnSesameTest, after_Reset_RequestSendMessage_is_delayed_until_Initialized)
{
    // build
    EXPECT_CALL(sesame, ResetReading());
    sesame.GetObserver().Initialized();

    EXPECT_CALL(sesame, MaxSendMessageSize()).WillOnce(testing::Return(1000));
    EXPECT_CALL(sesame, RequestSendMessage(98, services::SesameChannel::red));
    serviceProxy.RequestSend([this]()
        {
            serviceProxy.Method(5);
        });

    infra::ByteOutputStreamWriter::WithStorage<128> writer;
    sesame.GetObserver().SendMessageStreamAvailable(infra::UnOwnedSharedPtr(writer));

    // operate
    EXPECT_CALL(sesame, ResetReading());
    EXPECT_CALL(sesame, Reset());
    echo.Reset();

    // check
    serviceProxy.RequestSend([this]()
        {
            serviceProxy.MethodNoParameter();
        });

    EXPECT_CALL(sesame, MaxSendMessageSize()).WillOnce(testing::Return(1000));
    EXPECT_CALL(sesame, RequestSendMessage(98, services::SesameChannel::red));
    EXPECT_CALL(sesame, ResetReading());
    sesame.GetObserver().Initialized();
}

// Edge case: Reset when sesame *is* initialized (RequestSendMessage already called, stream in
// flight) must clear onGranted so the proxy can call RequestSend again without hitting the assert.
TEST_F(EchoOnSesameTest, Reset_cancels_in_flight_send_request_and_allows_retry)
{
    EXPECT_CALL(sesame, ResetReading());
    sesame.GetObserver().Initialized();

    EXPECT_CALL(sesame, MaxSendMessageSize()).WillOnce(testing::Return(1000));
    EXPECT_CALL(sesame, RequestSendMessage(98, services::SesameChannel::red));
    serviceProxy.RequestSend([this]()
        {
            serviceProxy.MethodNoParameter();
        });
    // Stream not yet delivered: sendingProxy == &serviceProxy, onGranted is set.

    EXPECT_CALL(sesame, ResetReading());
    EXPECT_CALL(sesame, Reset());
    echo.Reset();

    // Re-init and re-queue — must not hit really_assert(!this->onGranted).
    EXPECT_CALL(sesame, ResetReading());
    sesame.GetObserver().Initialized();

    EXPECT_CALL(sesame, MaxSendMessageSize()).WillOnce(testing::Return(1000));
    EXPECT_CALL(sesame, RequestSendMessage(98, services::SesameChannel::red));
    serviceProxy.RequestSend([this]()
        {
            serviceProxy.Method(5);
        });

    infra::ByteOutputStreamWriter::WithStorage<128> writer;
    sesame.GetObserver().SendMessageStreamAvailable(infra::UnOwnedSharedPtr(writer));
    EXPECT_EQ((std::vector<uint8_t>{ 1, (1 << 3) | 2, 2, 8, 5 }),
        (std::vector<uint8_t>(writer.Processed().begin(), writer.Processed().end())));
}

// Edge case: Reset when a second proxy is still waiting in the send queue (sendRequesters, not
// yet promoted to sendingProxy). Its onGranted must also be cleared.
TEST_F(EchoOnSesameTest, Reset_cancels_proxy_waiting_in_send_queue)
{
    services::ServiceStubProxy serviceProxy2{ echo };

    EXPECT_CALL(sesame, ResetReading());
    sesame.GetObserver().Initialized();

    // serviceProxy becomes sendingProxy immediately.
    EXPECT_CALL(sesame, MaxSendMessageSize()).WillOnce(testing::Return(1000));
    EXPECT_CALL(sesame, RequestSendMessage(98, services::SesameChannel::red));
    serviceProxy.RequestSend([this]()
        {
            serviceProxy.MethodNoParameter();
        });

    // serviceProxy2 is queued in sendRequesters (sendingProxy is already taken).
    serviceProxy2.RequestSend([&serviceProxy2]()
        {
            serviceProxy2.MethodNoParameter();
        });

    EXPECT_CALL(sesame, ResetReading());
    EXPECT_CALL(sesame, Reset());
    echo.Reset();

    // After Reset both proxies have onGranted == nullptr.
    // Calling RequestSend on either must not trigger the assert.
    EXPECT_CALL(sesame, ResetReading());
    sesame.GetObserver().Initialized();

    EXPECT_CALL(sesame, MaxSendMessageSize()).WillOnce(testing::Return(1000));
    EXPECT_CALL(sesame, RequestSendMessage(98, services::SesameChannel::red));
    serviceProxy2.RequestSend([&serviceProxy2]()
        {
            serviceProxy2.MethodNoParameter();
        });

    infra::ByteOutputStreamWriter::WithStorage<128> writer;
    sesame.GetObserver().SendMessageStreamAvailable(infra::UnOwnedSharedPtr(writer));
    EXPECT_EQ((std::vector<uint8_t>{ 1, (3 << 3) | 2, 0 }),
        (std::vector<uint8_t>(writer.Processed().begin(), writer.Processed().end())));
}

// Edge case: Reset clears the skipNextStream flag. A stale skipNextStream = true (set during
// CancelRequestSend for sendingProxy) must not silently swallow the first real stream of the
// new session when there are no pending sends at all before re-queuing.
TEST_F(EchoOnSesameTest, Reset_does_not_suppress_first_stream_after_reinit)
{
    EXPECT_CALL(sesame, ResetReading());
    sesame.GetObserver().Initialized();

    EXPECT_CALL(sesame, MaxSendMessageSize()).WillOnce(testing::Return(1000));
    EXPECT_CALL(sesame, RequestSendMessage(98, services::SesameChannel::red));
    serviceProxy.RequestSend([this]()
        {
            serviceProxy.MethodNoParameter();
        });
    // Stream not yet delivered.

    EXPECT_CALL(sesame, ResetReading());
    EXPECT_CALL(sesame, Reset());
    echo.Reset();
    EXPECT_CALL(sesame, ResetReading());
    sesame.GetObserver().Initialized();

    // Fresh send — must reach the proxy's GrantSend without being eaten by skipNextStream.
    EXPECT_CALL(sesame, MaxSendMessageSize()).WillOnce(testing::Return(1000));
    EXPECT_CALL(sesame, RequestSendMessage(98, services::SesameChannel::red));
    serviceProxy.RequestSend([this]()
        {
            serviceProxy.Method(5);
        });

    infra::ByteOutputStreamWriter::WithStorage<128> writer;
    sesame.GetObserver().SendMessageStreamAvailable(infra::UnOwnedSharedPtr(writer));
    EXPECT_EQ((std::vector<uint8_t>{ 1, (1 << 3) | 2, 2, 8, 5 }),
        (std::vector<uint8_t>(writer.Processed().begin(), writer.Processed().end())));
}

TEST_F(EchoOnSesameTest, invoke_service_proxy_method_after_previous_service_proxy_was_destroyed)
{
    EXPECT_CALL(sesame, ResetReading());
    sesame.GetObserver().Initialized();

    testing::StrictMock<testing::MockFunction<void(std::string)>> check;
    EXPECT_CALL(sesame, MaxSendMessageSize).WillRepeatedly(testing::Return(1000));
    EXPECT_CALL(sesame, RequestSendMessage)
        .WillOnce([&check]
            {
                check.Call("RequestSendMessage from optional service proxy");
            })
        .WillOnce([&check]
            {
                check.Call("RequestSendMessage from service proxy");
            });

    {
        testing::InSequence s;

        EXPECT_CALL(check, Call("RequestSendMessage from optional service proxy"));
        EXPECT_CALL(check, Call("optional service proxy destroyed"));
        EXPECT_CALL(check, Call("RequestSendMessage from service proxy"));
        EXPECT_CALL(check, Call("RequestSendMessage called after SendMssageStreamAvailable for destroyed optional service proxy is called"));
    }

    std::optional<services::ServiceStubProxy> optionalServiceProxy{ std::in_place, echo };
    testing::Sequence seq;

    optionalServiceProxy->RequestSend([&optionalServiceProxy]()
        {
            optionalServiceProxy->Method(4);
        });
    check.Call("optional service proxy destroyed");

    optionalServiceProxy.reset();

    serviceProxy.RequestSend([this]()
        {
            serviceProxy.Method(5);
        });

    infra::ByteOutputStreamWriter::WithStorage<128> writerToBeDiscarded;
    sesame.GetObserver().SendMessageStreamAvailable(infra::UnOwnedSharedPtr(writerToBeDiscarded));
    ASSERT_THAT(std::vector<uint8_t>(writerToBeDiscarded.Processed().begin(), writerToBeDiscarded.Processed().end()), testing::ElementsAreArray(std::vector<uint8_t>{}));
    check.Call("RequestSendMessage called after SendMssageStreamAvailable for destroyed optional service proxy is called");

    infra::ByteOutputStreamWriter::WithStorage<128> writer;
    sesame.GetObserver().SendMessageStreamAvailable(infra::UnOwnedSharedPtr(writer));
    EXPECT_THAT(std::vector<uint8_t>(writer.Processed().begin(), writer.Processed().end()), testing::ElementsAreArray(std::vector<uint8_t>{ 1, (1 << 3) | 2, 2, 8, 5 }));
}
