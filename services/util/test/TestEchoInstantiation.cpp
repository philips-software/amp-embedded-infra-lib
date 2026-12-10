#include "infra/event/test_helper/EventDispatcherWithWeakPtrFixture.hpp"
#include "infra/stream/StdVectorInputStream.hpp"
#include "infra/stream/StdVectorOutputStream.hpp"
#include "protobuf/echo/test_doubles/ServiceStub.hpp"
#include "services/util/EchoInstantiation.hpp"
#include "services/util/SerialCommunicationLoopback.hpp"
#include "gmock/gmock.h"
#include <array>

namespace
{
    template<std::size_t LeftSize, std::size_t RightSize>
    class EchoInstantiation
    {
    public:
        explicit EchoInstantiation(const services::EchoChannelRouting& routing = services::echoChannelRoutingAllRed)
            : leftEcho{ leftSerial, leftSerializerFactory, leftBlueSerializerFactory, routing }
            , rightEcho{ rightSerial, rightSerializerFactory, rightBlueSerializerFactory, routing }
        {}

        services::SerialCommunicationLoopback serial;

        hal::BufferedSerialCommunicationOnUnbuffered::WithStorage<LeftSize> leftSerial{ serial.Server() };
        services::MethodSerializerFactory::OnHeap leftSerializerFactory;
        services::MethodSerializerFactory::OnHeap leftBlueSerializerFactory;
        main_::EchoOnSesame::WithMessageSize<LeftSize, 2> leftEcho;

        hal::BufferedSerialCommunicationOnUnbuffered::WithStorage<RightSize> rightSerial{ serial.Client() };
        services::MethodSerializerFactory::OnHeap rightSerializerFactory;
        services::MethodSerializerFactory::OnHeap rightBlueSerializerFactory;
        main_::EchoOnSesame::WithMessageSize<RightSize, 2> rightEcho;
    };
}

class EchoInstantiationTest
    : public testing::Test
    , public infra::EventDispatcherWithWeakPtrFixture
    , public EchoInstantiation<256, 1024>
{
public:
    services::ServiceStubProxy serviceProxy{ leftEcho.echo };
    testing::StrictMock<services::ServiceStub> service{ rightEcho.echo };
};

TEST_F(EchoInstantiationTest, send_message)
{
    EXPECT_CALL(service, Method(5)).WillOnce(testing::Invoke([this]()
        {
            service.MethodDone();
        }));

    serviceProxy.RequestSend([this]()
        {
            serviceProxy.Method(5);
        });

    ExecuteAllActions();
}

TEST_F(EchoInstantiationTest, send_multiple_messages)
{
    EXPECT_CALL(service, Method(5)).Times(3).WillRepeatedly([this]()
        {
            service.MethodDone();
        });

    serviceProxy.RequestSend([this]()
        {
            serviceProxy.Method(5);

            serviceProxy.RequestSend([this]()
                {
                    serviceProxy.Method(5);

                    serviceProxy.RequestSend([this]()
                        {
                            serviceProxy.Method(5);
                        });
                });
        });

    ExecuteAllActions();
}

class EchoForwarderTest
    : public testing::Test
    , public infra::EventDispatcherWithWeakPtrFixture
    , public EchoInstantiation<256, 256>
{
public:
    explicit EchoForwarderTest(const services::EchoChannelRouting& routing = services::echoChannelRoutingAllRed)
        : EchoInstantiation<256, 256>{ routing }
    {}

    void ExpectAndSendRoundTrip(services::EchoChannel nodeChannel)
    {
        services::ServiceStubProxy indication{ rightEcho.echo, nodeChannel };
        services::ServiceStubProxy acknowledgement{ callerEcho.echo };
        testing::StrictMock<services::ServiceStub> callerService{ callerEcho.echo };
        testing::StrictMock<services::ServiceStub> nodeService{ rightEcho.echo, nodeChannel };

        testing::InSequence sequence;
        EXPECT_CALL(callerService, Method(5)).WillOnce([&callerService, &acknowledgement]()
            {
                callerService.MethodDone();
                acknowledgement.RequestSend([&acknowledgement]()
                    {
                        acknowledgement.Method(6);
                    });
            });
        EXPECT_CALL(nodeService, Method(6)).WillOnce([&nodeService]()
            {
                nodeService.MethodDone();
            });

        indication.RequestSend([&indication]()
            {
                indication.Method(5);
            });

        ExecuteAllActions();
    }

    services::SerialCommunicationLoopback plainSerial;
    main_::EchoOnSerialCommunication<256> callerEcho{ plainSerial.Server(), leftSerializerFactory };
    main_::EchoOnSerialCommunication<256> forwarderEcho{ plainSerial.Client(), leftSerializerFactory };
    main_::EchoForwarder<256, 2> forwarder{ forwarderEcho.echo, leftEcho.echo };
};

TEST_F(EchoForwarderTest, forwards_round_trip_on_default_red_channel)
{
    forwarder.AddService(services::ServiceStub::serviceId, services::ServiceStub::serviceId);
    ExpectAndSendRoundTrip(services::EchoChannel::red);
}

namespace
{
    const std::array<services::EchoChannelRoute, 1> serviceStubOnBlue{ { { services::ServiceStub::serviceId, services::EchoChannel::blue } } };
    const services::EchoChannelRoutingTable serviceStubOnBlueRouting{ infra::MakeRange(serviceStubOnBlue) };
}

class EchoForwarderBlueTest
    : public EchoForwarderTest
{
public:
    EchoForwarderBlueTest()
        : EchoForwarderTest{ serviceStubOnBlueRouting }
    {}
};

TEST_F(EchoForwarderBlueTest, forwards_round_trip_on_routed_blue_channel)
{
    forwarder.AddService(services::ServiceStub::serviceId, services::ServiceStub::serviceId);
    ExpectAndSendRoundTrip(services::EchoChannel::blue);
}
