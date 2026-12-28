#include "infra/stream/ByteInputStream.hpp"
#include "infra/util/SharedOptional.hpp"
#include "protobuf/echo/test_doubles/EchoMock.hpp"
#include "protobuf/echo/test_doubles/ServiceStub.hpp"
#include "services/util/EchoOnMessageCommunication.hpp"
#include "services/util/test_doubles/MessageCommunicationMock.hpp"
#include "gmock/gmock.h"
#include <cstdint>
#include <vector>

class EchoOnMessageCommunicationTest
    : public testing::Test
{
public:
    void ReceiveMessage(const std::vector<uint8_t>& message)
    {
        receivedMessage = message;
        communication.GetObserver().ReceivedMessage(reader.Emplace(infra::MakeRange(receivedMessage)));
    }

    services::MethodSerializerFactory::ForServices<services::ServiceStub>::AndProxies<services::ServiceStubProxy> serializerFactory;
    testing::StrictMock<services::EchoErrorPolicyMock> errorPolicy;
    testing::StrictMock<services::MessageCommunicationMock> communication;
    services::EchoOnMessageCommunication echo{ communication, serializerFactory, errorPolicy };
    testing::StrictMock<services::ServiceStub> service{ echo };

    std::vector<uint8_t> receivedMessage;
    infra::SharedOptional<infra::ByteInputStreamReader> reader;
};

TEST_F(EchoOnMessageCommunicationTest, Initialized_discards_partially_received_message)
{
    ReceiveMessage({ 1, (1 << 3) | 2, 2, 8 });

    communication.GetObserver().Initialized();

    EXPECT_CALL(service, Method(6)).WillOnce(testing::Invoke([this]()
        {
            service.MethodDone();
        }));
    ReceiveMessage({ 1, (1 << 3) | 2, 2, 8, 6 });
}
