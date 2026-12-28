#include "generated/echo/TestMessages.pb.hpp"
#include "infra/stream/ByteInputStream.hpp"
#include "infra/stream/ByteOutputStream.hpp"
#include "infra/stream/StdVectorOutputStream.hpp"
#include "infra/util/SharedPtr.hpp"
#include "protobuf/echo/EchoOnStreams.hpp"
#include "protobuf/echo/Serialization.hpp"
#include "protobuf/echo/test_doubles/DeferredSendEchoPolicy.hpp"
#include "protobuf/echo/test_doubles/EchoMock.hpp"
#include "protobuf/echo/test_doubles/ServiceStub.hpp"
#include "gmock/gmock.h"

namespace services
{
    class EchoOnStreamsMock
        : public EchoOnStreams
    {
    public:
        using EchoOnStreams::EchoOnStreams;

        MOCK_METHOD(infra::SharedPtr<MethodSerializer>, GrantSend, (ServiceProxy & proxy), (override));
        MOCK_METHOD(infra::SharedPtr<MethodDeserializer>, StartingMethod, (uint32_t serviceId, uint32_t methodId, infra::SharedPtr<MethodDeserializer>&& deserializer), (override));
        MOCK_METHOD(void, RequestSendStream, (std::size_t size), (override));
        MOCK_METHOD(void, MethodContents, (infra::SharedPtr<infra::StreamReaderWithRewinding> && reader), (override));
        MOCK_METHOD(void, ReleaseDeserializer, (), (override));

        using EchoOnStreams::DataReceived;
        using EchoOnStreams::Initialized;
        using EchoOnStreams::ReleaseReader;
        using EchoOnStreams::Reset;
        using EchoOnStreams::SendStreamAvailable;

        infra::SharedPtr<MethodSerializer> InheritedGrantSend(ServiceProxy& proxy)
        {
            return EchoOnStreams::GrantSend(proxy);
        }

        void InheritedMethodContents(infra::SharedPtr<infra::StreamReaderWithRewinding>&& reader)
        {
            EchoOnStreams::MethodContents(std::move(reader));
        }

        void InheritedReleaseDeserializer()
        {
            EchoOnStreams::ReleaseDeserializer();
        }
    };

    // A MethodSerializer whose Serialize always returns true (partlySent), simulating a
    // multi-stream send where the grant has already been consumed (onGranted auto-reset to
    // nullptr) but sendingProxy is still set.
    class PartlySentSerializer
        : public MethodSerializer
    {
    public:
        bool Serialize(infra::SharedPtr<infra::StreamWriter>&& writer) override
        {
            return true;
        }
    };

    class EchoPolicyMock
        : public EchoPolicy
    {
    public:
        MOCK_METHOD(bool, PendingRequestSend, (ServiceProxy & proxy), (const, override));
        MOCK_METHOD(void, CancelRequestSend, (ServiceProxy & proxy), (override));
    };
}

class EchoOnStreamsTest
    : public testing::Test
{
public:
    void UseInheritedReceiveHandling()
    {
        EXPECT_CALL(echo, StartingMethod(testing::_, testing::_, testing::_)).WillRepeatedly(testing::Invoke([](uint32_t serviceId, uint32_t methodId, infra::SharedPtr<services::MethodDeserializer>&& deserializer)
            {
                return std::move(deserializer);
            }));
        EXPECT_CALL(echo, MethodContents(testing::_)).WillRepeatedly(testing::Invoke([this](infra::SharedPtr<infra::StreamReaderWithRewinding>&& reader)
            {
                echo.InheritedMethodContents(std::move(reader));
            }));
        EXPECT_CALL(echo, ReleaseDeserializer()).WillRepeatedly(testing::Invoke([this]()
            {
                echo.InheritedReleaseDeserializer();
            }));
    }

    void ReceiveData(const std::vector<uint8_t>& newReceivedData)
    {
        receivedData = newReceivedData;
        echo.DataReceived(reader.Emplace(infra::MakeRange(receivedData)));
    }

    void ExpectMethodDone(uint32_t value)
    {
        EXPECT_CALL(service, Method(value)).WillOnce(testing::Invoke([this]()
            {
                service.MethodDone();
            }));
    }

    const std::vector<uint8_t> partOfHeader{ 1, (1 << 3) | 2 };
    const std::vector<uint8_t> headerAndPartOfContents{ 1, (1 << 3) | 2, 2, 8 };
    const std::vector<uint8_t> methodWithValue5{ 1, (1 << 3) | 2, 2, 8, 5 };
    const std::vector<uint8_t> methodWithValue6{ 1, (1 << 3) | 2, 2, 8, 6 };

    std::vector<uint8_t> receivedData;
    infra::SharedOptional<infra::ByteInputStreamReader> reader;
    testing::StrictMock<services::EchoErrorPolicyMock> errorPolicy;
    services::MethodSerializerFactory::ForServices<services::ServiceStub>::AndProxies<services::ServiceStubProxy> serializerFactory;
    services::DeferredSendEchoPolicy policy;
    testing::StrictMock<services::EchoPolicyMock> policyMock;
    testing::StrictMock<services::EchoOnStreamsMock> echo{ serializerFactory, errorPolicy };
    testing::StrictMock<services::ServiceStub> service{ echo };
    services::ServiceStubProxy serviceProxy{ echo };

    std::vector<uint8_t> data;
    infra::SharedOptional<infra::StdVectorOutputStreamWriter> writer;
};

TEST_F(EchoOnStreamsTest, send_method_without_parameter)
{
    EXPECT_CALL(echo, RequestSendStream(services::ServiceStubProxy::maxMessageSize + 2 * 10));
    serviceProxy.RequestSend([this]()
        {
            serviceProxy.MethodNoParameter();
        });

    EXPECT_CALL(echo, GrantSend(testing::Ref(serviceProxy))).WillOnce(testing::Invoke([this](services::ServiceProxy& serviceProxy)
        {
            return echo.InheritedGrantSend(serviceProxy);
        }));
    echo.SendStreamAvailable(writer.Emplace(data));
    EXPECT_EQ((std::vector<uint8_t>{ 1, 26, 0 }), data);
}

TEST_F(EchoOnStreamsTest, send_repeated_messages_split_over_two_streams)
{
    const std::array<services::Message, 4> messages{ 5, 6, 7, 8 };

    EXPECT_CALL(echo, RequestSendStream(testing::_));
    serviceProxy.RequestSend([this, &messages]()
        {
            serviceProxy.MethodRepeatedMessage(infra::MakeRange(messages));
        });

    EXPECT_CALL(echo, GrantSend(testing::Ref(serviceProxy))).WillOnce(testing::Invoke([this](services::ServiceProxy& proxy)
        {
            return echo.InheritedGrantSend(proxy);
        }));
    EXPECT_CALL(echo, RequestSendStream(testing::_));
    std::array<uint8_t, 7> firstPart{};
    infra::SharedOptional<infra::ByteOutputStreamWriter> firstWriter;
    echo.SendStreamAvailable(firstWriter.Emplace(infra::MakeRange(firstPart)));
    EXPECT_EQ((std::array<uint8_t, 7>{ 1, (5 << 3) | 2, 16, (1 << 3) | 2, 2, 1 << 3, 5 }), firstPart);

    echo.SendStreamAvailable(writer.Emplace(data));
    EXPECT_EQ((std::vector<uint8_t>{ (1 << 3) | 2, 2, 1 << 3, 6, (1 << 3) | 2, 2, 1 << 3, 7, (1 << 3) | 2, 2, 1 << 3, 8 }), data);
}

TEST_F(EchoOnStreamsTest, ReleaseReader_with_data_in_buffer)
{
    std::array<uint8_t, 64> data{ 1, (1 << 3) | 2, 64 };
    EXPECT_CALL(echo, StartingMethod(1, 1, testing::_)).WillOnce(testing::Invoke([](uint32_t serviceId, uint32_t methodId, infra::SharedPtr<services::MethodDeserializer>&& deserializer)
        {
            return std::move(deserializer);
        }));
    EXPECT_CALL(echo, MethodContents(testing::_));
    echo.DataReceived(reader.Emplace(infra::MakeRange(data)));

    echo.ReleaseReader();
}

TEST_F(EchoOnStreamsTest, Initialized_discards_partially_received_method_contents)
{
    UseInheritedReceiveHandling();
    ReceiveData(headerAndPartOfContents);

    echo.Initialized();

    ExpectMethodDone(6);
    ReceiveData(methodWithValue6);
}

TEST_F(EchoOnStreamsTest, Initialized_discards_partially_received_header)
{
    UseInheritedReceiveHandling();
    ReceiveData(partOfHeader);

    echo.Initialized();

    ExpectMethodDone(6);
    ReceiveData(methodWithValue6);
}

TEST_F(EchoOnStreamsTest, Initialized_keeps_executing_method_until_MethodDone)
{
    UseInheritedReceiveHandling();
    EXPECT_CALL(service, Method(5));
    ReceiveData(methodWithValue5);

    echo.Initialized();
    ReceiveData(methodWithValue6);

    ExpectMethodDone(6);
    service.MethodDone();
}

TEST_F(EchoOnStreamsTest, Initialized_twice_after_interrupted_send_does_not_block_next_send)
{
    const std::array<services::Message, 4> messages{ 5, 6, 7, 8 };

    EXPECT_CALL(echo, RequestSendStream(testing::_)).Times(2);
    serviceProxy.RequestSend([this, &messages]()
        {
            serviceProxy.MethodRepeatedMessage(infra::MakeRange(messages));
        });

    EXPECT_CALL(echo, GrantSend(testing::Ref(serviceProxy))).WillOnce(testing::Invoke([this](services::ServiceProxy& proxy)
        {
            return echo.InheritedGrantSend(proxy);
        }));
    std::array<uint8_t, 7> firstPart{};
    infra::SharedOptional<infra::ByteOutputStreamWriter> firstWriter;
    echo.SendStreamAvailable(firstWriter.Emplace(infra::MakeRange(firstPart)));

    echo.Initialized();
    echo.SendStreamAvailable(writer.Emplace(data));
    echo.Initialized();

    EXPECT_CALL(echo, RequestSendStream(testing::_));
    serviceProxy.RequestSend([this]()
        {
            serviceProxy.MethodNoParameter();
        });

    EXPECT_CALL(echo, GrantSend(testing::Ref(serviceProxy))).WillOnce(testing::Invoke([this](services::ServiceProxy& proxy)
        {
            return echo.InheritedGrantSend(proxy);
        }));
    echo.SendStreamAvailable(writer.Emplace(data));
    EXPECT_THAT(data, testing::ElementsAre(1, 26, 0));
}

TEST_F(EchoOnStreamsTest, reset_after_grant_with_partly_sent_does_not_crash)
{
    infra::SharedPtr<services::MethodSerializer> serializer = infra::MakeSharedOnHeap<services::PartlySentSerializer>();

    EXPECT_CALL(echo, RequestSendStream(testing::_));
    serviceProxy.RequestSend([this, &serializer]()
        {
            serviceProxy.SetSerializer(serializer);
        });

    // GrantSend fires onGranted (auto-reset to nullptr); Serialize returns true so
    // sendingProxy remains set — this is the state that used to crash on Reset().
    EXPECT_CALL(echo, GrantSend(testing::Ref(serviceProxy))).WillOnce(testing::Invoke([this](services::ServiceProxy& proxy)
        {
            return echo.InheritedGrantSend(proxy);
        }));
    EXPECT_CALL(echo, RequestSendStream(testing::_)); // partlySent triggers a stream request for the continuation
    echo.SendStreamAvailable(writer.Emplace(data));

    // Reset() must not crash even though sendingProxy != nullptr but onGranted == nullptr.
    echo.Reset();

    // After Reset the proxy's requested size must be cleared.
    EXPECT_EQ(serviceProxy.CurrentRequestedSize(), 0u);
}

TEST_F(EchoOnStreamsTest, send_is_operational_after_reset)
{
    EXPECT_CALL(echo, RequestSendStream(testing::_));
    serviceProxy.RequestSend([this]()
        {
            serviceProxy.MethodNoParameter();
        });

    echo.Reset();

    EXPECT_CALL(echo, RequestSendStream(testing::_));
    serviceProxy.RequestSend([this]()
        {
            serviceProxy.MethodNoParameter();
        });

    EXPECT_CALL(echo, GrantSend(testing::Ref(serviceProxy))).WillOnce(testing::Invoke([this](services::ServiceProxy& proxy)
        {
            return echo.InheritedGrantSend(proxy);
        }));
    echo.SendStreamAvailable(writer.Emplace(data));
    EXPECT_EQ((std::vector<uint8_t>{ 1, 26, 0 }), data);
}

TEST_F(EchoOnStreamsTest, cancel_of_request_deferred_by_policy_is_handled_by_policy)
{
    echo.SetPolicy(policy);
    policy.StartDeferring();

    serviceProxy.RequestSend([this]()
        {
            serviceProxy.MethodNoParameter();
        });
    EXPECT_THAT(policy.DeferredRequests(), testing::SizeIs(1));
    EXPECT_TRUE(policy.PendingRequestSend(serviceProxy));

    serviceProxy.CancelRequestSend();
    EXPECT_THAT(policy.DeferredRequests(), testing::IsEmpty());

    policy.GrantDeferredRequests();
}

TEST_F(EchoOnStreamsTest, cancel_of_request_not_deferred_by_policy_is_handled_by_echo)
{
    echo.SetPolicy(policy);

    EXPECT_CALL(echo, RequestSendStream(testing::_));
    serviceProxy.RequestSend([this]()
        {
            serviceProxy.MethodNoParameter();
        });

    serviceProxy.CancelRequestSend();

    echo.SendStreamAvailable(writer.Emplace(data));
    EXPECT_THAT(data, testing::IsEmpty());
}

TEST_F(EchoOnStreamsTest, cancel_of_queued_request_not_deferred_by_policy_is_handled_by_echo)
{
    echo.SetPolicy(policy);
    services::ServiceStubProxy otherServiceProxy{ echo };

    EXPECT_CALL(echo, RequestSendStream(testing::_));
    serviceProxy.RequestSend([this]()
        {
            serviceProxy.MethodNoParameter();
        });
    otherServiceProxy.RequestSend([&otherServiceProxy]()
        {
            otherServiceProxy.MethodNoParameter();
        });

    otherServiceProxy.CancelRequestSend();

    EXPECT_CALL(echo, GrantSend(testing::Ref(serviceProxy))).WillOnce(testing::Invoke([this](services::ServiceProxy& proxy)
        {
            return echo.InheritedGrantSend(proxy);
        }));
    echo.SendStreamAvailable(writer.Emplace(data));
    EXPECT_THAT(data, testing::ElementsAre(1, 26, 0));
}

TEST_F(EchoOnStreamsTest, cancel_of_requests_tracked_by_echo_does_not_consult_policy)
{
    echo.SetPolicy(policyMock);
    services::ServiceStubProxy otherServiceProxy{ echo };

    EXPECT_CALL(echo, RequestSendStream(testing::_));
    serviceProxy.RequestSend([this]()
        {
            serviceProxy.MethodNoParameter();
        });
    otherServiceProxy.RequestSend([&otherServiceProxy]()
        {
            otherServiceProxy.MethodNoParameter();
        });

    otherServiceProxy.CancelRequestSend();
    serviceProxy.CancelRequestSend();
}

TEST_F(EchoOnStreamsTest, cancel_of_request_deferred_by_policy_while_other_proxy_is_sending_is_handled_by_policy)
{
    echo.SetPolicy(policy);
    services::ServiceStubProxy deferredServiceProxy{ echo };

    EXPECT_CALL(echo, RequestSendStream(testing::_));
    serviceProxy.RequestSend([this]()
        {
            serviceProxy.MethodNoParameter();
        });

    policy.StartDeferring();
    deferredServiceProxy.RequestSend([&deferredServiceProxy]()
        {
            deferredServiceProxy.MethodNoParameter();
        });

    deferredServiceProxy.CancelRequestSend();
    EXPECT_THAT(policy.DeferredRequests(), testing::IsEmpty());

    EXPECT_CALL(echo, GrantSend(testing::Ref(serviceProxy))).WillOnce(testing::Invoke([this](services::ServiceProxy& proxy)
        {
            return echo.InheritedGrantSend(proxy);
        }));
    echo.SendStreamAvailable(writer.Emplace(data));
    EXPECT_THAT(data, testing::ElementsAre(1, 26, 0));
}

TEST_F(EchoOnStreamsTest, request_is_pending_until_granted)
{
    services::ServiceStubProxy otherServiceProxy{ echo };
    EXPECT_THAT(serviceProxy.PendingRequestSend(), testing::IsFalse());

    EXPECT_CALL(echo, RequestSendStream(testing::_));
    serviceProxy.RequestSend([this]()
        {
            serviceProxy.MethodNoParameter();
        });
    otherServiceProxy.RequestSend([&otherServiceProxy]()
        {
            otherServiceProxy.MethodNoParameter();
        });
    EXPECT_THAT(serviceProxy.PendingRequestSend(), testing::IsTrue());
    EXPECT_THAT(otherServiceProxy.PendingRequestSend(), testing::IsTrue());

    EXPECT_CALL(echo, GrantSend(testing::Ref(serviceProxy))).WillOnce(testing::Invoke([this](services::ServiceProxy& proxy)
        {
            return echo.InheritedGrantSend(proxy);
        }));
    EXPECT_CALL(echo, RequestSendStream(testing::_));
    echo.SendStreamAvailable(writer.Emplace(data));
    EXPECT_THAT(serviceProxy.PendingRequestSend(), testing::IsFalse());
    EXPECT_THAT(otherServiceProxy.PendingRequestSend(), testing::IsTrue());
}

TEST_F(EchoOnStreamsTest, granted_request_is_not_pending_while_partly_sent)
{
    infra::SharedPtr<services::MethodSerializer> serializer = infra::MakeSharedOnHeap<services::PartlySentSerializer>();

    EXPECT_CALL(echo, RequestSendStream(testing::_));
    serviceProxy.RequestSend([this, &serializer]()
        {
            serviceProxy.SetSerializer(serializer);
        });

    EXPECT_CALL(echo, GrantSend(testing::Ref(serviceProxy))).WillOnce(testing::Invoke([this](services::ServiceProxy& proxy)
        {
            return echo.InheritedGrantSend(proxy);
        }));
    EXPECT_CALL(echo, RequestSendStream(testing::_));
    echo.SendStreamAvailable(writer.Emplace(data));

    EXPECT_THAT(serviceProxy.PendingRequestSend(), testing::IsFalse());

    // End the partly sent request while serviceProxy is alive; the fixture destroys serviceProxy before echo
    echo.Reset();
}

TEST_F(EchoOnStreamsTest, request_is_not_pending_while_being_granted)
{
    EXPECT_CALL(echo, RequestSendStream(testing::_));
    serviceProxy.RequestSend([this]()
        {
            EXPECT_THAT(serviceProxy.PendingRequestSend(), testing::IsFalse());
            serviceProxy.MethodNoParameter();
        });

    EXPECT_CALL(echo, GrantSend(testing::Ref(serviceProxy))).WillOnce(testing::Invoke([this](services::ServiceProxy& proxy)
        {
            return echo.InheritedGrantSend(proxy);
        }));
    echo.SendStreamAvailable(writer.Emplace(data));
}

TEST_F(EchoOnStreamsTest, request_made_while_being_granted_is_pending)
{
    EXPECT_CALL(echo, RequestSendStream(testing::_));
    serviceProxy.RequestSend([this]()
        {
            serviceProxy.MethodNoParameter();
            serviceProxy.RequestSend([this]()
                {
                    serviceProxy.MethodNoParameter();
                });
            EXPECT_THAT(serviceProxy.PendingRequestSend(), testing::IsTrue());
        });

    EXPECT_CALL(echo, GrantSend(testing::Ref(serviceProxy))).WillOnce(testing::Invoke([this](services::ServiceProxy& proxy)
        {
            return echo.InheritedGrantSend(proxy);
        }));
    EXPECT_CALL(echo, RequestSendStream(testing::_));
    echo.SendStreamAvailable(writer.Emplace(data));
    EXPECT_THAT(serviceProxy.PendingRequestSend(), testing::IsTrue());
}

TEST_F(EchoOnStreamsTest, request_deferred_by_policy_is_pending_until_cancelled)
{
    echo.SetPolicy(policy);
    policy.StartDeferring();

    serviceProxy.RequestSend([this]()
        {
            serviceProxy.MethodNoParameter();
        });
    EXPECT_THAT(serviceProxy.PendingRequestSend(), testing::IsTrue());

    serviceProxy.CancelRequestSend();
    EXPECT_THAT(serviceProxy.PendingRequestSend(), testing::IsFalse());
}

TEST_F(EchoOnStreamsTest, requests_cancelled_by_reset_are_not_pending)
{
    services::ServiceStubProxy otherServiceProxy{ echo };

    EXPECT_CALL(echo, RequestSendStream(testing::_));
    serviceProxy.RequestSend([this]()
        {
            serviceProxy.MethodNoParameter();
        });
    otherServiceProxy.RequestSend([&otherServiceProxy]()
        {
            otherServiceProxy.MethodNoParameter();
        });

    echo.Reset();

    EXPECT_THAT(serviceProxy.PendingRequestSend(), testing::IsFalse());
    EXPECT_THAT(otherServiceProxy.PendingRequestSend(), testing::IsFalse());
}
