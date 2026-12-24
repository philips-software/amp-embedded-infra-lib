#include "protobuf/echo/Echo.hpp"
#include "protobuf/echo/test_doubles/EchoMock.hpp"
#include "protobuf/echo/test_doubles/ServiceStub.hpp"
#include "gmock/gmock.h"
#include <array>
#include <gtest/gtest.h>
#include <type_traits>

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
    serviceProxy.GrantSend();
    EXPECT_TRUE(granted);
}

TEST(EchoChannelRoutingTest, all_red_routes_every_service_to_red)
{
    EXPECT_THAT(services::echoChannelRoutingAllRed.ChannelForService(7), testing::Eq(services::EchoChannel::red));
}

TEST(EchoChannelRoutingTest, table_routes_listed_service_to_its_channel)
{
    static constexpr std::array<services::EchoChannelRoute, 2> routes{ { { 3, services::EchoChannel::red }, { 7, services::EchoChannel::blue } } };
    services::EchoChannelRoutingTable routing{ infra::MakeRange(routes) };

    EXPECT_THAT(routing.ChannelForService(3), testing::Eq(services::EchoChannel::red));
    EXPECT_THAT(routing.ChannelForService(7), testing::Eq(services::EchoChannel::blue));
}

TEST(EchoChannelRoutingTest, table_routes_unlisted_service_to_red)
{
    static constexpr std::array<services::EchoChannelRoute, 1> routes{ { { 7, services::EchoChannel::blue } } };
    services::EchoChannelRoutingTable routing{ infra::MakeRange(routes) };

    EXPECT_THAT(routing.ChannelForService(8), testing::Eq(services::EchoChannel::red));
}

namespace
{
    struct OtherServiceStub
    {
        static constexpr uint32_t serviceId = 2;
    };

    using StubRoutes = services::EchoChannelRoutes<
        services::EchoChannelServices<services::EchoChannel::red, OtherServiceStub>,
        services::EchoChannelServices<services::EchoChannel::blue, services::ServiceStub, services::ServiceStubProxy>>;

    static_assert(std::is_same_v<StubRoutes::RedSerializerFactory, services::MethodSerializerFactory::ForServices<OtherServiceStub>::AndProxies<>>);
    static_assert(std::is_same_v<StubRoutes::BlueSerializerFactory, services::MethodSerializerFactory::ForServices<services::ServiceStub>::AndProxies<services::ServiceStubProxy>>);

    using ForwardingRoutes = services::EchoChannelRoutes<
        services::EchoChannelServices<services::EchoChannel::red, services::ServiceStub>,
        services::EchoChannelForwardedServices<services::EchoChannel::blue, OtherServiceStub>>;

    static_assert(std::is_same_v<ForwardingRoutes::RedSerializerFactory, services::MethodSerializerFactory::ForServices<services::ServiceStub>::AndProxies<>>);
    static_assert(std::is_same_v<ForwardingRoutes::BlueSerializerFactory, services::MethodSerializerFactory::ForServices<>::AndProxies<>>);
}

TEST(EchoChannelRoutesTest, routing_routes_each_listed_service_to_its_channel)
{
    StubRoutes::Routing routing;

    EXPECT_THAT(routing.ChannelForService(OtherServiceStub::serviceId), testing::Eq(services::EchoChannel::red));
    EXPECT_THAT(routing.ChannelForService(services::ServiceStub::serviceId), testing::Eq(services::EchoChannel::blue));
    EXPECT_THAT(routing.ChannelForService(9), testing::Eq(services::EchoChannel::red));
}

TEST(EchoChannelRoutesTest, routing_routes_forwarded_service_to_its_channel)
{
    ForwardingRoutes::Routing routing;

    EXPECT_THAT(routing.ChannelForService(OtherServiceStub::serviceId), testing::Eq(services::EchoChannel::blue));
    EXPECT_THAT(routing.ChannelForService(services::ServiceStub::serviceId), testing::Eq(services::EchoChannel::red));
}
