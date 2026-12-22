#include "protobuf/echo/test_doubles/EchoMock.hpp"
#include "protobuf/echo/test_doubles/ServiceStub.hpp"
#include "gmock/gmock.h"
#include <gtest/gtest.h>

namespace
{
    class EchoPolicyWithPendingRequestMock
        : public services::EchoPolicy
    {
    public:
        MOCK_METHOD(bool, PendingRequestSend, (services::ServiceProxy & proxy), (const, override));
    };

    class ForwardingEcho
        : public services::Echo
    {
    public:
        explicit ForwardingEcho(services::Echo& echo)
            : echo{ echo }
        {}

        void ServiceDone() override
        {
            echo.ServiceDone();
        }

        services::MethodSerializerFactory& SerializerFactory() override
        {
            return echo.SerializerFactory();
        }

        void SetPolicy(services::EchoPolicy& policy) override
        {
            echo.SetPolicy(policy);
        }

    private:
        void RequestSend(services::ServiceProxy& serviceProxy) override
        {
            ForwardRequestSend(echo, serviceProxy);
        }

        void CancelRequestSend(services::ServiceProxy& serviceProxy) override
        {
            ForwardCancelRequestSend(echo, serviceProxy);
        }

        services::Echo& echo;
    };
}

class EchoTest
    : public testing::Test
{
public:
    testing::StrictMock<services::EchoMock> echo;
    services::ServiceStubProxy serviceProxy{ echo };
};

#ifndef EMIL_MUTATION_TESTING
TEST_F(EchoTest, request_send_while_already_awaiting_grant_aborts)
{
    EXPECT_CALL(echo, RequestSend(testing::Ref(serviceProxy)));
    serviceProxy.RequestSend([]() {});

    EXPECT_DEATH(
        {
            serviceProxy.RequestSend([]() {});
        },
        "");

    // Cancel to not trigger mock
    EXPECT_CALL(echo, CancelRequestSend(testing::Ref(serviceProxy)));
    serviceProxy.CancelRequestSend();
}
#endif

TEST_F(EchoTest, default_policy_has_no_pending_request_send)
{
    services::EchoPolicy policy;

    EXPECT_FALSE(policy.PendingRequestSend(serviceProxy));
}

#ifndef EMIL_MUTATION_TESTING
TEST_F(EchoTest, default_policy_aborts_on_cancel_request_send)
{
    services::EchoPolicy policy;

    EXPECT_DEATH(policy.CancelRequestSend(serviceProxy), "");
}
#endif

TEST_F(EchoTest, default_policy_cancels_request_send_that_is_pending)
{
    testing::StrictMock<EchoPolicyWithPendingRequestMock> policy;

    EXPECT_CALL(policy, PendingRequestSend(testing::Ref(serviceProxy))).WillOnce(testing::Return(true));
    policy.CancelRequestSend(serviceProxy);
}

TEST_F(EchoTest, decorator_forwards_request_and_cancel_to_wrapped_echo)
{
    ForwardingEcho forwardingEcho{ echo };
    services::ServiceStubProxy forwardedProxy{ forwardingEcho };

    EXPECT_CALL(echo, RequestSend(testing::Ref(forwardedProxy)));
    forwardedProxy.RequestSend([]() {});

    EXPECT_CALL(echo, CancelRequestSend(testing::Ref(forwardedProxy)));
    forwardedProxy.CancelRequestSend();
}

TEST_F(EchoTest, cancel_clears_pending_grant_and_notifies_echo)
{
    EXPECT_CALL(echo, RequestSend(testing::Ref(serviceProxy)));
    serviceProxy.RequestSend([]() {});

    EXPECT_CALL(echo, CancelRequestSend(testing::Ref(serviceProxy)));
    serviceProxy.CancelRequestSend();
}

TEST_F(EchoTest, cancel_clears_requested_size)
{
    EXPECT_CALL(echo, RequestSend(testing::Ref(serviceProxy)));
    serviceProxy.RequestSend([]() {});
    EXPECT_NE(serviceProxy.CurrentRequestedSize(), 0);

    EXPECT_CALL(echo, CancelRequestSend(testing::Ref(serviceProxy)));
    serviceProxy.CancelRequestSend();
    EXPECT_EQ(serviceProxy.CurrentRequestedSize(), 0);
}

TEST_F(EchoTest, cancel_and_retry_request_send_succeeds)
{
    // First request
    EXPECT_CALL(echo, RequestSend(testing::Ref(serviceProxy)));
    serviceProxy.RequestSend([]() {});

    // Cancel it
    EXPECT_CALL(echo, CancelRequestSend(testing::Ref(serviceProxy)));
    serviceProxy.CancelRequestSend();

    // Second request on the same proxy must not assert
    EXPECT_CALL(echo, RequestSend(testing::Ref(serviceProxy)));
    bool granted = false;
    serviceProxy.RequestSend([&granted]()
        {
            granted = true;
        });
    EXPECT_FALSE(granted);

    // Grant it to verify the new callback fires
    echo.GrantSendTo(serviceProxy);
    EXPECT_TRUE(granted);
}
