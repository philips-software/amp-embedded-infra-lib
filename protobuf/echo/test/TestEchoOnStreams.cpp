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
#include <limits>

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

TEST_F(EchoOnStreamsTest, Initialized_discards_method_contents_held_by_deserializer)
{
    UseInheritedReceiveHandling();
    infra::SharedPtr<infra::StreamReaderWithRewinding> heldContents;
    EXPECT_CALL(echo, MethodContents(testing::_))
        .WillOnce(testing::Invoke([&heldContents](infra::SharedPtr<infra::StreamReaderWithRewinding>&& reader)
            {
                heldContents = std::move(reader);
            }))
        .RetiresOnSaturation();
    ReceiveData(headerAndPartOfContents);

    echo.Initialized();
    ReceiveData(methodWithValue6);

    ExpectMethodDone(6);
    EXPECT_THAT(heldContents->ExtractContiguousRange(std::numeric_limits<std::size_t>::max()), testing::IsEmpty());
    heldContents = nullptr;
}

TEST_F(EchoOnStreamsTest, message_is_received_after_repeated_Initialized_without_partial_message)
{
    UseInheritedReceiveHandling();

    echo.Initialized();
    echo.Initialized();

    ExpectMethodDone(6);
    ReceiveData(methodWithValue6);
}

TEST_F(EchoOnStreamsTest, receiving_after_Reset_without_Initialized_aborts)
{
    UseInheritedReceiveHandling();
    echo.Reset();

    EXPECT_DEATH(
        {
            ExpectMethodDone(6);
            ReceiveData(methodWithValue6);
        },
        "");
}

TEST_F(EchoOnStreamsTest, Reset_requires_Initialized_after_discarded_contents_are_released)
{
    UseInheritedReceiveHandling();
    infra::SharedPtr<infra::StreamReaderWithRewinding> heldContents;
    EXPECT_CALL(echo, MethodContents(testing::_))
        .WillOnce(testing::Invoke([&heldContents](infra::SharedPtr<infra::StreamReaderWithRewinding>&& reader)
            {
                heldContents = std::move(reader);
            }))
        .RetiresOnSaturation();
    ReceiveData(headerAndPartOfContents);
    echo.Initialized();

    echo.Reset();
    heldContents = nullptr;

    EXPECT_DEATH(ReceiveData(methodWithValue6), "");
}

TEST_F(EchoOnStreamsTest, receiving_after_Reset_and_Initialized_discards_partial_message)
{
    UseInheritedReceiveHandling();
    ReceiveData(headerAndPartOfContents);

    echo.Reset();
    echo.Initialized();

    ExpectMethodDone(6);
    ReceiveData(methodWithValue6);
}

TEST_F(EchoOnStreamsTest, reset_after_grant_with_partly_sent_does_not_crash)
{
    // A MethodSerializer whose Serialize always returns true (partlySent), simulating a
    // multi-stream send where the grant has already been consumed (onGranted auto-reset to
    // nullptr) but sendingProxy is still set.
    struct PartlySentSerializer
        : services::MethodSerializer
    {
        bool Serialize(infra::SharedPtr<infra::StreamWriter>&& writer) override
        {
            return true;
        }
    };

    infra::SharedPtr<services::MethodSerializer> serializer = infra::MakeSharedOnHeap<PartlySentSerializer>();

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
