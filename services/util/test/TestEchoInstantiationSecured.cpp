#include "generated/echo/TracingSesameSecurity.pb.hpp"
#include "hal/generic/SynchronousRandomDataGeneratorGeneric.hpp"
#include "infra/stream/StdVectorInputStream.hpp"
#include "infra/stream/StdVectorOutputStream.hpp"
#include "infra/timer/test_helper/ClockFixture.hpp"
#include "protobuf/echo/test_doubles/ServiceStub.hpp"
#include "services/tracer/GlobalTracer.hpp"
#include "services/tracer/TracerWithPrefix.hpp"
#include "services/tracer/TracingEchoInstantiationSecured.hpp"
#include "services/util/EchoInstantiationSecured.hpp"
#include "services/util/SerialCommunicationLoopback.hpp"
#include "gmock/gmock.h"

namespace
{
    template<std::size_t LeftSize, std::size_t RightSize>
    class EchoInstantiationSecuredSymmetricKey
    {
    public:
        hal::SynchronousRandomDataGeneratorGeneric randomDataGenerator;
        services::SerialCommunicationLoopback serial;

        services::SesameSecured::KeyType keyA{ 1, 2 };
        services::SesameSecured::KeyType keyB{ 3, 4 };
        services::SesameSecured::IvType ivA{ 5, 6 };
        services::SesameSecured::IvType ivB{ 7, 8 };
        services::SesameSecured::KeyMaterial keyMaterialLeft{ keyA, ivA, keyB, ivB };
        services::SesameSecured::KeyMaterial keyMaterialRight{ keyB, ivB, keyA, ivA };

        hal::BufferedSerialCommunicationOnUnbuffered::WithStorage<LeftSize> leftSerial{ serial.Server() };
        services::MethodSerializerFactory::OnHeap leftSerializerFactory;
        services::MethodSerializerFactory::OnHeap leftBlueSerializerFactory;
        typename main_::EchoOnSesameSecuredSymmetricKey::WithMessageSize<LeftSize, 2>::WithCryptoMbedTls leftEcho{ leftSerial, leftSerializerFactory, leftBlueSerializerFactory, services::echoChannelRoutingAllRed, keyMaterialLeft, randomDataGenerator };

        hal::BufferedSerialCommunicationOnUnbuffered::WithStorage<RightSize> rightSerial{ serial.Client() };
        services::MethodSerializerFactory::OnHeap rightSerializerFactory;
        services::MethodSerializerFactory::OnHeap rightBlueSerializerFactory;
        typename main_::EchoOnSesameSecuredSymmetricKey::WithMessageSize<RightSize, 2>::WithCryptoMbedTls rightEcho{ rightSerial, rightSerializerFactory, rightBlueSerializerFactory, services::echoChannelRoutingAllRed, keyMaterialRight, randomDataGenerator };

        services::ServiceStubProxy serviceProxy{ leftEcho.echo };
        testing::StrictMock<services::ServiceStub> service{ rightEcho.echo };
    };
}

class EchoInstantiationSecuredSymmetricKeyTest
    : public testing::Test
    , public infra::ClockFixture
    , public EchoInstantiationSecuredSymmetricKey<256, 1024>
{};

TEST_F(EchoInstantiationSecuredSymmetricKeyTest, send_message)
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

TEST_F(EchoInstantiationSecuredSymmetricKeyTest, send_multiple_messages)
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

class EchoInstantiationSecuredSymmetricKeySlicedTest
    : public testing::Test
    , public infra::ClockFixture
    , public EchoInstantiationSecuredSymmetricKey<128, 128>
{
public:
    EchoInstantiationSecuredSymmetricKeySlicedTest()
    {
        payload.resize(payload.max_size());
    }

    void SendSlicedMessage(services::ServiceStubProxy& proxy)
    {
        proxy.RequestSend([this, &proxy]()
            {
                proxy.MethodBytes(infra::MakeRange(payload));
            });
    }

    infra::BoundedVector<uint8_t>::WithMaxSize<64> payload;
    std::array<services::ServiceStubProxy, 4> slicedMessageProxies{ services::ServiceStubProxy{ leftEcho.echo }, services::ServiceStubProxy{ leftEcho.echo },
        services::ServiceStubProxy{ leftEcho.echo }, services::ServiceStubProxy{ leftEcho.echo } };
};

TEST_F(EchoInstantiationSecuredSymmetricKeySlicedTest, sliced_messages_are_received_while_a_method_is_still_executing)
{
    bool methodNoParameterInvoked = false;
    EXPECT_CALL(service, MethodNoParameter()).WillOnce(testing::Invoke([&methodNoParameterInvoked]()
        {
            methodNoParameterInvoked = true;
        }));
    EXPECT_CALL(service, MethodBytes(testing::_)).Times(slicedMessageProxies.size()).WillRepeatedly(testing::Invoke([this](const infra::BoundedVector<uint8_t>& value)
        {
            EXPECT_THAT(value, testing::ElementsAreArray(payload.begin(), payload.end()));
            service.MethodDone();
        }));

    serviceProxy.RequestSend([this]()
        {
            serviceProxy.MethodNoParameter();
        });
    for (auto& proxy : slicedMessageProxies)
        SendSlicedMessage(proxy);

    ExecuteAllActions();
    ASSERT_TRUE(methodNoParameterInvoked);

    service.MethodDone();
    ExecuteAllActions();
}

namespace
{
    class EchoInstantiationSecuredDiffieHellmanKeyMaterial
    {
    public:
        hal::SynchronousRandomDataGeneratorGeneric randomDataGenerator;
        services::SerialCommunicationLoopback serial;

        services::CertificateAndPrivateKey rootCaCertificateMaterial{ services::GenerateRootCertificate(randomDataGenerator) };
        services::EcSecP256r1PrivateKey rootCaPrivateKey{ randomDataGenerator };
        services::EcSecP256r1Certificate rootCaCertificate{ rootCaPrivateKey, "CN=Root", rootCaPrivateKey, "CN=Root", randomDataGenerator };
        std::string rootCaCertificatePem{ infra::AsStdString(rootCaCertificate.Pem()) };
        infra::BoundedVector<uint8_t>::WithMaxSize<512> rootCaCertificateDer{ rootCaCertificate.Der() };

        services::CertificateAndPrivateKey deviceCertificateMaterial{ services::GenerateDeviceCertificate(rootCaPrivateKey, randomDataGenerator) };
        services::EcSecP256r1PrivateKey privateKeyLeft{ randomDataGenerator };
        std::string privateKeyLeftPem{ infra::AsStdString(privateKeyLeft.Pem()) };
        services::EcSecP256r1PrivateKey::DerEncoded privateKeyLeftDer{ privateKeyLeft.Der() };
        services::EcSecP256r1Certificate certificateLeft{ privateKeyLeft, "CN=left", rootCaPrivateKey, "CN=Root", randomDataGenerator };
        std::string certificateLeftPem{ infra::AsStdString(certificateLeft.Pem()) };
        infra::BoundedVector<uint8_t>::WithMaxSize<512> certificateLeftDer{ certificateLeft.Der() };

        services::EcSecP256r1PrivateKey privateKeyRight{ randomDataGenerator };
        std::string privateKeyRightPem{ infra::AsStdString(privateKeyRight.Pem()) };
        services::EcSecP256r1PrivateKey::DerEncoded privateKeyRightDer{ privateKeyRight.Der() };
        services::EcSecP256r1Certificate certificateRight{ privateKeyRight, "CN=right", rootCaPrivateKey, "CN=Root", randomDataGenerator };
        std::string certificateRightPem{ infra::AsStdString(certificateRight.Pem()) };
        infra::BoundedVector<uint8_t>::WithMaxSize<512> certificateRightDer{ certificateRight.Der() };

        services::EchoPolicyDiffieHellman::KeyMaterial keyMaterialLeft{ infra::MakeRange(certificateLeftDer), infra::MakeRange(privateKeyLeftDer), infra::MakeRange(rootCaCertificateDer) };
        services::EchoPolicyDiffieHellman::KeyMaterial keyMaterialRight{ infra::MakeRange(certificateRightDer), infra::MakeRange(privateKeyRightDer), infra::MakeRange(rootCaCertificateDer) };
    };

    template<std::size_t LeftSize, std::size_t RightSize>
    class EchoInstantiationSecuredDiffieHellman
        : public EchoInstantiationSecuredDiffieHellmanKeyMaterial
    {
    public:
        services::TracerWithPrefix tracerLeft{ "Left ", services::GlobalTracer() };
        hal::BufferedSerialCommunicationOnUnbuffered::WithStorage<LeftSize> leftSerial{ serial.Server() };
        services::MethodSerializerFactory::OnHeap leftSerializerFactory;
        services::MethodSerializerFactory::OnHeap leftBlueSerializerFactory;
        typename main_::TracingEchoOnSesameSecuredDiffieHellman::WithCryptoAndMessageSize<services::CryptoMbedTls, LeftSize, 2> leftEcho{ leftSerial, leftSerializerFactory, leftBlueSerializerFactory, services::echoChannelRoutingAllRed, tracerLeft, services::echoErrorPolicyAbortOnMessageFormatError, services::immediatelyGranted, keyMaterialLeft, randomDataGenerator };

        services::TracerWithPrefix tracerRight{ "Right                                                      ", services::GlobalTracer() };
        hal::BufferedSerialCommunicationOnUnbuffered::WithStorage<RightSize> rightSerial{ serial.Client() };
        services::MethodSerializerFactory::OnHeap rightSerializerFactory;
        services::MethodSerializerFactory::OnHeap rightBlueSerializerFactory;
        typename main_::TracingEchoOnSesameSecuredDiffieHellman::WithCryptoAndMessageSize<services::CryptoMbedTls, RightSize, 2> rightEcho{ rightSerial, rightSerializerFactory, rightBlueSerializerFactory, services::echoChannelRoutingAllRed, tracerRight, services::echoErrorPolicyAbortOnMessageFormatError, services::immediatelyGranted, keyMaterialRight, randomDataGenerator };

        services::ServiceStubProxy serviceProxy{ leftEcho.echo };
        testing::StrictMock<services::ServiceStub> service{ rightEcho.echo };

        sesame_security::DiffieHellmanKeyEstablishmentNameTracer diffieHellmanKeyEstablishmentTracerLeft{ leftEcho.echo };
        sesame_security::DiffieHellmanKeyEstablishmentNameTracer diffieHellmanKeyEstablishmentTracerRight{ rightEcho.echo };
    };
}

class EchoInstantiationSecuredDiffieHellmanTest
    : public testing::Test
    , public infra::ClockFixture
    , public EchoInstantiationSecuredDiffieHellman<4000, 4000>
{};

TEST_F(EchoInstantiationSecuredDiffieHellmanTest, send_message)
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

TEST_F(EchoInstantiationSecuredDiffieHellmanTest, send_multiple_messages)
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

namespace
{
    template<std::size_t LeftSize, std::size_t RightSize>
    class EchoInstantiationSecuredDiffieHellmanUntraced
        : public EchoInstantiationSecuredDiffieHellmanKeyMaterial
    {
    public:
        hal::BufferedSerialCommunicationOnUnbuffered::WithStorage<LeftSize> leftSerial{ serial.Server() };
        services::MethodSerializerFactory::OnHeap leftSerializerFactory;
        services::MethodSerializerFactory::OnHeap leftBlueSerializerFactory;
        typename main_::EchoOnSesameSecuredDiffieHellman::WithCryptoAndMessageSize<services::CryptoMbedTls, LeftSize, 2> leftEcho{ leftSerial, leftSerializerFactory, leftBlueSerializerFactory, services::echoChannelRoutingAllRed, services::echoErrorPolicyAbortOnMessageFormatError, services::immediatelyGranted, keyMaterialLeft, randomDataGenerator };

        hal::BufferedSerialCommunicationOnUnbuffered::WithStorage<RightSize> rightSerial{ serial.Client() };
        services::MethodSerializerFactory::OnHeap rightSerializerFactory;
        services::MethodSerializerFactory::OnHeap rightBlueSerializerFactory;
        typename main_::EchoOnSesameSecuredDiffieHellman::WithCryptoAndMessageSize<services::CryptoMbedTls, RightSize, 2> rightEcho{ rightSerial, rightSerializerFactory, rightBlueSerializerFactory, services::echoChannelRoutingAllRed, services::echoErrorPolicyAbortOnMessageFormatError, services::immediatelyGranted, keyMaterialRight, randomDataGenerator };

        services::ServiceStubProxy serviceProxy{ leftEcho.echo };
        testing::StrictMock<services::ServiceStub> service{ rightEcho.echo };
    };
}

class EchoInstantiationSecuredDiffieHellmanUntracedTest
    : public testing::Test
    , public infra::ClockFixture
    , public EchoInstantiationSecuredDiffieHellmanUntraced<4000, 4000>
{};

TEST_F(EchoInstantiationSecuredDiffieHellmanUntracedTest, send_message)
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
