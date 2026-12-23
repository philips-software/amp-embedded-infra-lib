#include "hal/generic/SynchronousRandomDataGeneratorGeneric.hpp"
#include "infra/timer/test_helper/ClockFixture.hpp"
#include "infra/util/ByteRange.hpp"
#include "infra/util/SharedPtr.hpp"
#include "infra/util/test_helper/MockHelpers.hpp"
#include "services/network/ConnectionMbedTls.hpp"
#include "services/network/MbedTlsSession.hpp"
#include "services/network/test_doubles/Certificates.hpp"
#include "services/network/test_doubles/ConnectionFactoryWithNameResolverStub.hpp"
#include "services/network/test_doubles/ConnectionLoopBack.hpp"
#include "services/network/test_doubles/ConnectionMock.hpp"
#include "services/network/test_doubles/ConnectionStub.hpp"
#include "services/util/ConfigurationStore.hpp"
#include "services/util/Sha256MbedTls.hpp"
#include "services/util/test_doubles/ConfigurationStoreMock.hpp"
#include "gmock/gmock.h"
#include <algorithm>

#if defined(MBEDTLS4_EMIL_CONFIG_H)
TEST(MbedTlsConfigurationTest, configured_cipher_suites_are_available)
{
    const auto* cipherSuites = mbedtls_ssl_list_ciphersuites();
    ASSERT_THAT(cipherSuites[0], testing::Eq(MBEDTLS_TLS_ECDHE_RSA_WITH_AES_128_GCM_SHA256));
    ASSERT_THAT(cipherSuites[1], testing::Eq(MBEDTLS_TLS1_3_AES_128_GCM_SHA256));
    EXPECT_THAT(cipherSuites[2], testing::Eq(0));
    EXPECT_THAT(mbedtls_ssl_ciphersuite_from_id(cipherSuites[0]), testing::NotNull());
    EXPECT_THAT(mbedtls_ssl_ciphersuite_from_id(cipherSuites[1]), testing::NotNull());
}
#endif

class ConnectionMbedTlsTest
    : public testing::Test
    , public infra::ClockFixture
{
public:
    ConnectionMbedTlsTest()
        : thisListener(infra::UnOwnedSharedPtr(*this))
        , connectionFactory(network, serverCertificates, randomDataGenerator)
    {
        serverCertificates.AddCertificateAuthority(services::testCaCertificate);
        serverCertificates.AddOwnCertificate(services::testServerCertificate, services::testServerKey, randomDataGenerator);

        clientCertificates.AddCertificateAuthority(services::testCaCertificate);
        clientCertificates.AddOwnCertificate(services::testClientCertificate, services::testClientKey, randomDataGenerator);
    }

    void ExpectServerIdentityRejected(infra::BoundedConstString expectedServerName)
    {
        services::ConnectionFactoryWithNameResolverMbedTls::WithMaxConnectionsListenersAndConnectors<2, 1> tlsNetworkClient(nameResolverNetwork, clientCertificates, randomDataGenerator);
        services::ConnectionFactoryMbedTls::WithMaxConnectionsListenersAndConnectors<2, 1, 0> tlsNetworkServer(loopBackNetwork, serverCertificates, randomDataGenerator);
        infra::SharedPtr<void> listener = tlsNetworkServer.Listen(1234, serverObserverFactory);
        infra::SharedOptional<services::ConnectionObserverStub> serverObserver;
        infra::SharedOptional<services::ConnectionObserverStub> clientObserver;
        auto client = clientObserver.Emplace();

        EXPECT_CALL(clientByNameObserverFactory, Hostname()).WillRepeatedly(testing::Return(expectedServerName));
        EXPECT_CALL(clientByNameObserverFactory, Port()).WillOnce(testing::Return(1234));
        services::ConnectionFactoryWithNameResolver& clientFactory = tlsNetworkClient;
        clientFactory.Connect(clientByNameObserverFactory);

        EXPECT_CALL(serverObserverFactory, ConnectionAccepted(testing::_, testing::_))
            .WillOnce(testing::Invoke([&](infra::AutoResetFunction<void(infra::SharedPtr<services::ConnectionObserver> connectionObserver)> createdObserver, services::IPAddress)
                {
                    createdObserver(serverObserver.Emplace());
                }));
        EXPECT_CALL(clientByNameObserverFactory, ConnectionEstablished(testing::_))
            .WillOnce(testing::Invoke([&](infra::AutoResetFunction<void(infra::SharedPtr<services::ConnectionObserver> connectionObserver)> createdObserver)
                {
                    createdObserver(client);
                }));

        ExecuteAllActions();
        EXPECT_THAT(client->IsAttached(), testing::IsFalse());
    }

    services::ServerConnectionObserverFactoryMock serverObserverFactory;
    services::ClientConnectionObserverFactoryMock clientObserverFactory;
    services::ClientConnectionObserverFactoryWithNameResolverMock clientByNameObserverFactory;
    services::ServerConnectionObserverFactory* serverConnectionObserverFactory;
    testing::StrictMock<services::ConnectionFactoryMock> network;
    services::ConnectionLoopBackFactory loopBackNetwork;
    services::ConnectionFactoryWithNameResolverStub nameResolverNetwork{ loopBackNetwork, {} };
    hal::SynchronousRandomDataGeneratorGeneric randomDataGenerator;
    infra::SharedPtr<void> thisListener;
    services::CertificatesMbedTls serverCertificates;
    services::CertificatesMbedTls clientCertificates;
    services::ConnectionFactoryMbedTls::WithMaxConnectionsListenersAndConnectors<2, 1, 1> connectionFactory;
};

TEST_F(ConnectionMbedTlsTest, when_allocation_on_network_fails_Listen_returns_nullptr)
{
    EXPECT_CALL(network, Listen(1234, testing::_, services::IPVersions::both)).WillOnce(testing::DoAll(infra::SaveRef<1>(&serverConnectionObserverFactory), testing::Return(nullptr)));
    infra::SharedPtr<void> listener = connectionFactory.Listen(1234, serverObserverFactory);
    EXPECT_EQ(nullptr, listener);
}

TEST_F(ConnectionMbedTlsTest, when_listener_allocation_fails_Listen_returns_nullptr)
{
    EXPECT_CALL(network, Listen(1234, testing::_, services::IPVersions::both)).WillOnce(testing::DoAll(infra::SaveRef<1>(&serverConnectionObserverFactory), testing::Return(thisListener)));
    infra::SharedPtr<void> listener1 = connectionFactory.Listen(1234, serverObserverFactory);
    infra::SharedPtr<void> listener2 = connectionFactory.Listen(1234, serverObserverFactory);
    EXPECT_EQ(nullptr, listener2);
}

TEST_F(ConnectionMbedTlsTest, Listen_returns_listener)
{
    EXPECT_CALL(network, Listen(1234, testing::_, services::IPVersions::both)).WillOnce(testing::DoAll(infra::SaveRef<1>(&serverConnectionObserverFactory), testing::Return(thisListener)));
    infra::SharedPtr<void> listener = connectionFactory.Listen(1234, serverObserverFactory);
    EXPECT_NE(nullptr, listener);
}

TEST_F(ConnectionMbedTlsTest, create_connection)
{
    services::ConnectionFactoryWithNameResolverMbedTls::WithMaxConnectionsListenersAndConnectors<2, 1> tlsNetworkClient(nameResolverNetwork, clientCertificates, randomDataGenerator);
    services::ConnectionFactoryMbedTls::WithMaxConnectionsListenersAndConnectors<2, 1, 0> tlsNetworkServer(loopBackNetwork, serverCertificates, randomDataGenerator);
    infra::SharedPtr<void> listener = tlsNetworkServer.Listen(1234, serverObserverFactory);

    EXPECT_CALL(clientByNameObserverFactory, Hostname()).WillRepeatedly(testing::Return("es.philips.local"));
    EXPECT_CALL(clientByNameObserverFactory, Port()).WillOnce(testing::Return(1234));
    services::ConnectionFactoryWithNameResolver& clientFactory = tlsNetworkClient;
    clientFactory.Connect(clientByNameObserverFactory);

    infra::SharedOptional<services::ConnectionObserverMock> observer1;
    infra::SharedOptional<services::ConnectionObserverMock> observer2;
    EXPECT_CALL(serverObserverFactory, ConnectionAccepted(testing::_, testing::_))
        .WillOnce(testing::Invoke([&](infra::AutoResetFunction<void(infra::SharedPtr<services::ConnectionObserver> connectionObserver)> createdObserver, services::IPAddress address)
            {
                createdObserver(observer1.Emplace());
            }));
    EXPECT_CALL(clientByNameObserverFactory, ConnectionEstablished(testing::_))
        .WillOnce(testing::Invoke([&](infra::AutoResetFunction<void(infra::SharedPtr<services::ConnectionObserver> connectionObserver)> createdObserver)
            {
                createdObserver(observer2.Emplace());
            }));
    ExecuteAllActions();
    observer1->Subject().AbortAndDestroy();
}

TEST_F(ConnectionMbedTlsTest, connection_rejects_a_mismatched_server_name)
{
    ExpectServerIdentityRejected("wrong.example");
}

TEST_F(ConnectionMbedTlsTest, direct_ip_connection_without_a_server_name)
{
    services::ConnectionFactoryMbedTls::WithMaxConnectionsListenersAndConnectors<2, 0, 1> tlsNetworkClient(loopBackNetwork, clientCertificates, randomDataGenerator);
    services::ConnectionFactoryMbedTls::WithMaxConnectionsListenersAndConnectors<2, 1, 0> tlsNetworkServer(loopBackNetwork, serverCertificates, randomDataGenerator);
    infra::SharedPtr<void> listener = tlsNetworkServer.Listen(1234, serverObserverFactory);
    infra::SharedOptional<services::ConnectionObserverStub> serverObserver;
    infra::SharedOptional<services::ConnectionObserverStub> clientObserver;
    auto client = clientObserver.Emplace();

    EXPECT_CALL(clientObserverFactory, Port()).WillOnce(testing::Return(1234));
    services::ConnectionFactory& clientFactory = tlsNetworkClient;
    clientFactory.Connect(clientObserverFactory);
    EXPECT_CALL(serverObserverFactory, ConnectionAccepted(testing::_, testing::_))
        .WillOnce(testing::Invoke([&](infra::AutoResetFunction<void(infra::SharedPtr<services::ConnectionObserver> connectionObserver)> createdObserver, services::IPAddress)
            {
                createdObserver(serverObserver.Emplace());
            }));
    EXPECT_CALL(clientObserverFactory, Address());
    EXPECT_CALL(clientObserverFactory, ConnectionEstablished(testing::_))
        .WillOnce(testing::Invoke([&](infra::AutoResetFunction<void(infra::SharedPtr<services::ConnectionObserver> connectionObserver)> createdObserver)
            {
                createdObserver(client);
            }));

    ExecuteAllActions();
#if MBEDTLS_VERSION_MAJOR < 4
    ASSERT_THAT(client->IsAttached(), testing::IsTrue());
    serverObserver->Subject().AbortAndDestroy();
#else
    EXPECT_THAT(client->IsAttached(), testing::IsFalse());
#endif
}

TEST_F(ConnectionMbedTlsTest, synchronous_failure_inside_connect_frees_the_connector)
{
    services::ConnectionFactoryMbedTls::WithMaxConnectionsListenersAndConnectors<2, 0, 1> tlsNetworkClient(network, clientCertificates, randomDataGenerator);

    EXPECT_CALL(network, Connect(testing::_)).WillOnce(testing::Invoke([](services::ClientConnectionObserverFactory& factory)
        {
            factory.ConnectionFailed(services::ClientConnectionObserverFactory::refused);
        }));
    EXPECT_CALL(clientObserverFactory, ConnectionFailed(services::ClientConnectionObserverFactory::refused));
    tlsNetworkClient.Connect(clientObserverFactory);

    EXPECT_CALL(network, Connect(testing::_));
    tlsNetworkClient.Connect(clientObserverFactory);

    EXPECT_CALL(network, CancelConnect(testing::_));
    tlsNetworkClient.CancelConnect(clientObserverFactory);
}

TEST_F(ConnectionMbedTlsTest, client_reconnecting_from_a_synchronous_failure_is_forwarded_once_the_connector_is_freed)
{
    services::ConnectionFactoryMbedTls::WithMaxConnectionsListenersAndConnectors<2, 0, 1> tlsNetworkClient(network, clientCertificates, randomDataGenerator);
    testing::StrictMock<services::ClientConnectionObserverFactoryMock> secondObserverFactory;
    testing::InSequence sequence;

    EXPECT_CALL(network, Connect(testing::_)).WillOnce(testing::Invoke([](services::ClientConnectionObserverFactory& factory)
        {
            factory.ConnectionFailed(services::ClientConnectionObserverFactory::refused);
        }));
    EXPECT_CALL(clientObserverFactory, ConnectionFailed(services::ClientConnectionObserverFactory::refused)).WillOnce(testing::InvokeWithoutArgs([&]()
        {
            tlsNetworkClient.Connect(secondObserverFactory);
        }));
    EXPECT_CALL(network, Connect(testing::_));
    tlsNetworkClient.Connect(clientObserverFactory);

    EXPECT_CALL(network, CancelConnect(testing::_));
    tlsNetworkClient.CancelConnect(secondObserverFactory);
}

TEST_F(ConnectionMbedTlsTest, send_and_receive_data)
{
    services::ConnectionFactoryMbedTls::WithMaxConnectionsListenersAndConnectors<2, 1, 0> tlsNetworkServer(loopBackNetwork, serverCertificates, randomDataGenerator);
    services::ConnectionFactoryWithNameResolverMbedTls::WithMaxConnectionsListenersAndConnectors<2, 1> tlsNetworkClient(nameResolverNetwork, clientCertificates, randomDataGenerator);
    infra::SharedPtr<void> listener = tlsNetworkServer.Listen(1234, serverObserverFactory);

    EXPECT_CALL(clientByNameObserverFactory, Hostname()).WillRepeatedly(testing::Return("es.philips.local"));
    EXPECT_CALL(clientByNameObserverFactory, Port()).WillOnce(testing::Return(1234));
    tlsNetworkClient.Connect(clientByNameObserverFactory);

    infra::SharedOptional<services::ConnectionObserverStub> observer1;
    infra::SharedOptional<services::ConnectionObserverStub> observer2;
    EXPECT_CALL(serverObserverFactory, ConnectionAccepted(testing::_, testing::_))
        .WillOnce(testing::Invoke([&](infra::AutoResetFunction<void(infra::SharedPtr<services::ConnectionObserver> connectionObserver)> createdObserver, services::IPAddress address)
            {
                createdObserver(observer1.Emplace());
            }));
    EXPECT_CALL(clientByNameObserverFactory, ConnectionEstablished(testing::_))
        .WillOnce(testing::Invoke([&](infra::AutoResetFunction<void(infra::SharedPtr<services::ConnectionObserver> connectionObserver)> createdObserver)
            {
                createdObserver(observer2.Emplace());
            }));
    ExecuteAllActions();

    observer2->SendData(std::vector<uint8_t>{ 1, 2, 3, 4 });
    ExecuteAllActions();
    EXPECT_EQ((std::vector<uint8_t>{ 1, 2, 3, 4 }), observer1->receivedData);

    observer1->SendData(std::vector<uint8_t>{ 5, 6, 7, 8 });
    ExecuteAllActions();
    EXPECT_EQ((std::vector<uint8_t>{ 5, 6, 7, 8 }), observer2->receivedData);

    observer1->Subject().AbortAndDestroy();
}

#if defined(MBEDTLS_SSL_ASYNC_PRIVATE)
namespace
{
    class CertificatesMbedTlsWithAsynchronousSigning
        : public services::CertificatesMbedTls
    {
    public:
        void Config(mbedtls_ssl_config& sslConfig) override
        {
            services::CertificatesMbedTls::Config(sslConfig);
            // Mbed TLS supports asynchronous private key operations in TLS 1.2 servers only
            mbedtls_ssl_conf_max_tls_version(&sslConfig, MBEDTLS_SSL_VERSION_TLS1_2);
            mbedtls_ssl_conf_async_private_cb(&sslConfig, &Start, &Resume, nullptr, this);
        }

        bool SigningStarted() const
        {
            return signingStarted;
        }

        void CompleteSigning()
        {
            signingCompleted = true;
            auto connection = pendingConnection.lock();
            pendingConnection = nullptr;
            ASSERT_THAT(connection, testing::NotNull());
            connection->ResumeHandshake();
        }

    private:
        static CertificatesMbedTlsWithAsynchronousSigning& FromContext(mbedtls_ssl_context* context)
        {
            return *static_cast<CertificatesMbedTlsWithAsynchronousSigning*>(mbedtls_ssl_conf_get_async_config_data(mbedtls_ssl_context_get_config(context)));
        }

        static int Start(mbedtls_ssl_context* context, mbedtls_x509_crt*, mbedtls_md_type_t algorithm, const unsigned char* hash, size_t hashSize)
        {
            auto& self = FromContext(context);
            self.signingStarted = true;
            self.algorithm = algorithm;
            self.hash.assign(hash, hash + hashSize);
            self.pendingConnection = services::ConnectionMbedTls::FromTlsContext(*context);
            return MBEDTLS_ERR_SSL_ASYNC_IN_PROGRESS;
        }

        static int Resume(mbedtls_ssl_context* context, unsigned char* output, size_t* outputSize, size_t outputCapacity)
        {
            auto& self = FromContext(context);
            if (!self.signingCompleted)
                return MBEDTLS_ERR_SSL_ASYNC_IN_PROGRESS;

            return mbedtls_pk_sign(&self.privateKey, self.algorithm, self.hash.data(), self.hash.size(), output, outputCapacity, outputSize);
        }

        mbedtls_md_type_t algorithm = MBEDTLS_MD_NONE;
        std::vector<uint8_t> hash;
        infra::WeakPtr<services::ConnectionMbedTls> pendingConnection;
        bool signingStarted = false;
        bool signingCompleted = false;
    };
}

TEST_F(ConnectionMbedTlsTest, server_handshake_waits_for_asynchronous_signature)
{
    CertificatesMbedTlsWithAsynchronousSigning asynchronousServerCertificates;
    asynchronousServerCertificates.AddCertificateAuthority(services::testCaCertificate);
    asynchronousServerCertificates.AddOwnCertificate(services::testServerCertificate, services::testServerKey, randomDataGenerator);

    services::ConnectionFactoryMbedTls::WithMaxConnectionsListenersAndConnectors<2, 1, 0> tlsNetworkServer(loopBackNetwork, asynchronousServerCertificates, randomDataGenerator);
    services::ConnectionFactoryWithNameResolverMbedTls::WithMaxConnectionsListenersAndConnectors<2, 1> tlsNetworkClient(nameResolverNetwork, clientCertificates, randomDataGenerator);
    infra::SharedPtr<void> listener = tlsNetworkServer.Listen(1234, serverObserverFactory);

    EXPECT_CALL(clientByNameObserverFactory, Hostname()).WillRepeatedly(testing::Return("es.philips.local"));
    EXPECT_CALL(clientByNameObserverFactory, Port()).WillOnce(testing::Return(1234));
    tlsNetworkClient.Connect(clientByNameObserverFactory);

    infra::SharedOptional<services::ConnectionObserverStub> observer1;
    infra::SharedOptional<services::ConnectionObserverStub> observer2;
    EXPECT_CALL(serverObserverFactory, ConnectionAccepted(testing::_, testing::_))
        .WillOnce(testing::Invoke([&](infra::AutoResetFunction<void(infra::SharedPtr<services::ConnectionObserver> connectionObserver)> createdObserver, services::IPAddress address)
            {
                createdObserver(observer1.Emplace());
            }));
    EXPECT_CALL(clientByNameObserverFactory, ConnectionEstablished(testing::_))
        .WillOnce(testing::Invoke([&](infra::AutoResetFunction<void(infra::SharedPtr<services::ConnectionObserver> connectionObserver)> createdObserver)
            {
                createdObserver(observer2.Emplace());
            }));
    ExecuteAllActions();
    EXPECT_TRUE(asynchronousServerCertificates.SigningStarted());

    observer2->SendData(std::vector<uint8_t>{ 1, 2, 3, 4 });
    ExecuteAllActions();
    EXPECT_TRUE(observer1->receivedData.empty());

    asynchronousServerCertificates.CompleteSigning();
    ExecuteAllActions();
    EXPECT_EQ((std::vector<uint8_t>{ 1, 2, 3, 4 }), observer1->receivedData);

    observer1->SendData(std::vector<uint8_t>{ 5, 6, 7, 8 });
    ExecuteAllActions();
    EXPECT_EQ((std::vector<uint8_t>{ 5, 6, 7, 8 }), observer2->receivedData);

    observer1->Subject().AbortAndDestroy();
}
#endif

TEST_F(ConnectionMbedTlsTest, reopen_connection)
{
    services::ConnectionFactoryMbedTls::WithMaxConnectionsListenersAndConnectors<2, 1, 0> tlsNetworkServer(loopBackNetwork, serverCertificates, randomDataGenerator);
    services::ConnectionFactoryWithNameResolverMbedTls::WithMaxConnectionsListenersAndConnectors<2, 1> tlsNetworkClient(nameResolverNetwork, clientCertificates, randomDataGenerator);
    infra::SharedPtr<void> listener = tlsNetworkServer.Listen(1234, serverObserverFactory);
    EXPECT_CALL(clientByNameObserverFactory, Hostname()).WillRepeatedly(testing::Return("es.philips.local"));

    {
        EXPECT_CALL(clientByNameObserverFactory, Port()).WillOnce(testing::Return(1234));
        tlsNetworkClient.Connect(clientByNameObserverFactory);

        infra::SharedOptional<services::ConnectionObserverStub> observer1;
        infra::SharedOptional<services::ConnectionObserverStub> observer2;
        EXPECT_CALL(serverObserverFactory, ConnectionAccepted(testing::_, testing::_))
            .WillOnce(testing::Invoke([&](infra::AutoResetFunction<void(infra::SharedPtr<services::ConnectionObserver> connectionObserver)> createdObserver, services::IPAddress address)
                {
                    createdObserver(observer1.Emplace());
                }));
        EXPECT_CALL(clientByNameObserverFactory, ConnectionEstablished(testing::_))
            .WillOnce(testing::Invoke([&](infra::AutoResetFunction<void(infra::SharedPtr<services::ConnectionObserver> connectionObserver)> createdObserver)
                {
                    createdObserver(observer2.Emplace());
                }));
        ExecuteAllActions();

        observer1->Subject().AbortAndDestroy();
    }

    {
        EXPECT_CALL(clientByNameObserverFactory, Port()).WillOnce(testing::Return(1234));
        tlsNetworkClient.Connect(clientByNameObserverFactory);

        infra::SharedOptional<services::ConnectionObserverStub> observer1;
        infra::SharedOptional<services::ConnectionObserverStub> observer2;
        EXPECT_CALL(serverObserverFactory, ConnectionAccepted(testing::_, testing::_))
            .WillOnce(testing::Invoke([&](infra::AutoResetFunction<void(infra::SharedPtr<services::ConnectionObserver> connectionObserver)> createdObserver, services::IPAddress address)
                {
                    createdObserver(observer1.Emplace());
                }));
        EXPECT_CALL(clientByNameObserverFactory, ConnectionEstablished(testing::_))
            .WillOnce(testing::Invoke([&](infra::AutoResetFunction<void(infra::SharedPtr<services::ConnectionObserver> connectionObserver)> createdObserver)
                {
                    createdObserver(observer2.Emplace());
                }));
        ExecuteAllActions();

        observer1->Subject().AbortAndDestroy();
    }
}

TEST_F(ConnectionMbedTlsTest, persistent_session_reopen_connection)
{
    infra::BoundedVector<network::MbedTlsPersistedSession>::WithMaxSize<1> stores;
    testing::StrictMock<services::ConfigurationStoreInterfaceMock> configInterface;
    services::ConfigurationStoreAccess<infra::BoundedVector<network::MbedTlsPersistedSession>> configStore{ configInterface, stores };
    services::Sha256MbedTls sha256;
    services::MbedTlsSessionHasher mbedTlsHasher{ sha256 };
    services::MbedTlsSessionStoragePersistent::WithMaxSize<1> persistentStorage{ configStore, mbedTlsHasher };

    services::ConnectionFactoryMbedTls::WithMaxConnectionsListenersAndConnectors<2, 1, 0> tlsNetworkServer(loopBackNetwork, serverCertificates, randomDataGenerator);
    services::ConnectionFactoryWithNameResolverMbedTls::CustomSessionStorageWithMaxConnectionsListenersAndConnectors<2, 1> tlsNetworkClient(persistentStorage, nameResolverNetwork, clientCertificates, randomDataGenerator);
    infra::SharedPtr<void> listener = tlsNetworkServer.Listen(1234, serverObserverFactory);
    EXPECT_CALL(clientByNameObserverFactory, Hostname()).WillRepeatedly(testing::Return("es.philips.local"));

    {
        EXPECT_CALL(clientByNameObserverFactory, Port()).WillOnce(testing::Return(1234));
        tlsNetworkClient.Connect(clientByNameObserverFactory);

        infra::SharedOptional<services::ConnectionObserverStub> observer1;
        infra::SharedOptional<services::ConnectionObserverStub> observer2;

        EXPECT_CALL(serverObserverFactory, ConnectionAccepted(testing::_, testing::_))
            .WillOnce(testing::Invoke([&](infra::AutoResetFunction<void(infra::SharedPtr<services::ConnectionObserver> connectionObserver)> createdObserver, services::IPAddress address)
                {
                    createdObserver(observer1.Emplace());
                }));
        EXPECT_CALL(configInterface, Write());
        EXPECT_CALL(clientByNameObserverFactory, ConnectionEstablished(testing::_))
            .WillOnce(testing::Invoke([&](infra::AutoResetFunction<void(infra::SharedPtr<services::ConnectionObserver> connectionObserver)> createdObserver)
                {
                    createdObserver(observer2.Emplace());
                }));
        ExecuteAllActions();

        observer1->Subject().AbortAndDestroy();
    }

    {
        EXPECT_CALL(clientByNameObserverFactory, Port()).WillOnce(testing::Return(1234));
        tlsNetworkClient.Connect(clientByNameObserverFactory);

        infra::SharedOptional<services::ConnectionObserverStub> observer1;
        infra::SharedOptional<services::ConnectionObserverStub> observer2;
        EXPECT_CALL(serverObserverFactory, ConnectionAccepted(testing::_, testing::_))
            .WillOnce(testing::Invoke([&](infra::AutoResetFunction<void(infra::SharedPtr<services::ConnectionObserver> connectionObserver)> createdObserver, services::IPAddress address)
                {
                    createdObserver(observer1.Emplace());
                }));
        EXPECT_CALL(configInterface, Write());
        EXPECT_CALL(clientByNameObserverFactory, ConnectionEstablished(testing::_))
            .WillOnce(testing::Invoke([&](infra::AutoResetFunction<void(infra::SharedPtr<services::ConnectionObserver> connectionObserver)> createdObserver)
                {
                    createdObserver(observer2.Emplace());
                }));
        ExecuteAllActions();

        observer1->Subject().AbortAndDestroy();
    }
}

TEST_F(ConnectionMbedTlsTest, persistent_session_fails_deserialize)
{
    infra::BoundedVector<network::MbedTlsPersistedSession>::WithMaxSize<1> stores;
    testing::StrictMock<services::ConfigurationStoreInterfaceMock> configInterface;
    services::ConfigurationStoreAccess<infra::BoundedVector<network::MbedTlsPersistedSession>> configStore{ configInterface, stores };
    services::Sha256MbedTls sha256;
    services::MbedTlsSessionHasher mbedTlsHasher{ sha256 };
    services::MbedTlsSessionStoragePersistent::WithMaxSize<1> persistentStorage{ configStore, mbedTlsHasher };

    infra::BoundedVector<network::MbedTlsPersistedSession>::WithMaxSize<2> newStores;
    services::ConfigurationStoreAccess<infra::BoundedVector<network::MbedTlsPersistedSession>> newConfigStore{ configInterface, newStores };

    services::ConnectionFactoryMbedTls::WithMaxConnectionsListenersAndConnectors<2, 1, 0> tlsNetworkServer(loopBackNetwork, serverCertificates, randomDataGenerator);
    services::ConnectionFactoryWithNameResolverMbedTls::CustomSessionStorageWithMaxConnectionsListenersAndConnectors<2, 1> tlsNetworkClient(persistentStorage, nameResolverNetwork, clientCertificates, randomDataGenerator);
    infra::SharedPtr<void> listener = tlsNetworkServer.Listen(1234, serverObserverFactory);
    EXPECT_CALL(clientByNameObserverFactory, Hostname()).WillRepeatedly(testing::Return("es.philips.local"));

    {
        EXPECT_CALL(clientByNameObserverFactory, Port()).WillOnce(testing::Return(1234));
        tlsNetworkClient.Connect(clientByNameObserverFactory);

        infra::SharedOptional<services::ConnectionObserverStub> observer1;
        infra::SharedOptional<services::ConnectionObserverStub> observer2;

        EXPECT_CALL(serverObserverFactory, ConnectionAccepted(testing::_, testing::_))
            .WillOnce(testing::Invoke([&](infra::AutoResetFunction<void(infra::SharedPtr<services::ConnectionObserver> connectionObserver)> createdObserver, services::IPAddress address)
                {
                    createdObserver(observer1.Emplace());
                }));
        EXPECT_CALL(configInterface, Write());
        EXPECT_CALL(clientByNameObserverFactory, ConnectionEstablished(testing::_))
            .WillOnce(testing::Invoke([&](infra::AutoResetFunction<void(infra::SharedPtr<services::ConnectionObserver> connectionObserver)> createdObserver)
                {
                    createdObserver(observer2.Emplace());
                }));
        ExecuteAllActions();

        observer1->Subject().AbortAndDestroy();
    }

    {
        newConfigStore->emplace_back();
        std::copy(stores.back().serializedSession.begin(), stores.back().serializedSession.end(), std::back_inserter(newConfigStore->back().serializedSession));
        newConfigStore->emplace_back();
        EXPECT_EQ(newConfigStore->size(), 2);
        services::MbedTlsSessionStoragePersistent::WithMaxSize<2> newPersistentStorage{ newConfigStore, mbedTlsHasher };
        EXPECT_EQ(newConfigStore->size(), 1);
    }
}

TEST_F(ConnectionMbedTlsTest, mbedtls_session_fails_deserialize)
{
    network::MbedTlsPersistedSession persistedSession;
    auto sessionDeserialize = services::MbedTlsSession(persistedSession);
    EXPECT_FALSE(sessionDeserialize.IsDeserialized());
}

#if defined(MBEDTLS_SSL_PROTO_TLS1_3)
class MbedTlsSessionTest
    : public testing::Test
{
public:
    void PersistTls13ClientSession(mbedtls_ms_time_t ticketReceptionTime, network::MbedTlsPersistedSession& persisted)
    {
        mbedtls_ssl_session session;
        mbedtls_ssl_session_init(&session);
        session.MBEDTLS_PRIVATE(endpoint) = MBEDTLS_SSL_IS_CLIENT;
        session.MBEDTLS_PRIVATE(tls_version) = MBEDTLS_SSL_VERSION_TLS1_3;
        session.MBEDTLS_PRIVATE(ciphersuite) = MBEDTLS_TLS1_3_AES_128_GCM_SHA256;
        session.MBEDTLS_PRIVATE(ticket_lifetime) = ticketLifetimeInSeconds;
        session.MBEDTLS_PRIVATE(ticket_reception_time) = ticketReceptionTime;

        std::size_t length = 0;
        persisted.clientSessionObtained = true;
        persisted.serializedSession.resize(persisted.serializedSession.max_size());
        auto result = mbedtls_ssl_session_save(&session, persisted.serializedSession.begin(), persisted.serializedSession.size(), &length);
        persisted.serializedSession.resize(length);
        mbedtls_ssl_session_free(&session);

        ASSERT_THAT(result, testing::Eq(0));
    }

    mbedtls_ms_time_t TicketReceptionTimeOf(services::MbedTlsSession& session)
    {
        network::MbedTlsPersistedSession reserialized;
        services::MbedTlsSession::Serialize(session, reserialized);

        mbedtls_ssl_session loaded;
        mbedtls_ssl_session_init(&loaded);
        mbedtls_ssl_session_load(&loaded, reserialized.serializedSession.begin(), reserialized.serializedSession.size());
        auto receptionTime = loaded.MBEDTLS_PRIVATE(ticket_reception_time);
        mbedtls_ssl_session_free(&loaded);

        return receptionTime;
    }

    const uint32_t ticketLifetimeInSeconds = 604800;
    const mbedtls_ms_time_t oneHourInMilliseconds = 3600000;
};

TEST_F(MbedTlsSessionTest, deserialized_session_restarts_ticket_age_received_in_previous_run)
{
    network::MbedTlsPersistedSession persisted;
    PersistTls13ClientSession(mbedtls_ms_time() + oneHourInMilliseconds, persisted);

    auto before = mbedtls_ms_time();
    services::MbedTlsSession session{ persisted };
    auto after = mbedtls_ms_time();

    ASSERT_THAT(session.IsDeserialized(), testing::IsTrue());
    EXPECT_THAT(TicketReceptionTimeOf(session), testing::AllOf(testing::Ge(before), testing::Le(after)));
}
#endif

class ConnectionWithNameResolverMbedTlsTest
    : public testing::Test
    , public infra::ClockFixture
{
public:
    ConnectionWithNameResolverMbedTlsTest()
    {
        clientCertificates.AddCertificateAuthority(services::testCaCertificate);
        clientCertificates.AddOwnCertificate(services::testClientCertificate, services::testClientKey, randomDataGenerator);
    }

    testing::StrictMock<services::ClientConnectionObserverFactoryWithNameResolverMock> clientObserverFactory;
    testing::StrictMock<services::ConnectionFactoryWithNameResolverMock> network;
    hal::SynchronousRandomDataGeneratorGeneric randomDataGenerator;
    services::CertificatesMbedTls clientCertificates;
    std::optional<services::ConnectionWithHostnameMock> connection;
};

TEST_F(ConnectionWithNameResolverMbedTlsTest, cancel_connection)
{
    services::ConnectionFactoryWithNameResolverMbedTls::WithMaxConnectionsListenersAndConnectors<2, 1> tlsNetworkClient(network, clientCertificates, randomDataGenerator);

    EXPECT_CALL(network, Connect(testing::_));
    tlsNetworkClient.Connect(clientObserverFactory);

    EXPECT_CALL(network, CancelConnect(testing::_));
    tlsNetworkClient.CancelConnect(clientObserverFactory);
}

TEST_F(ConnectionWithNameResolverMbedTlsTest, synchronous_failure_inside_connect_frees_the_connector)
{
    services::ConnectionFactoryWithNameResolverMbedTls::WithMaxConnectionsListenersAndConnectors<2, 1> tlsNetworkClient(network, clientCertificates, randomDataGenerator);

    EXPECT_CALL(network, Connect(testing::_)).WillOnce(testing::Invoke([](services::ClientConnectionObserverFactoryWithNameResolver& factory)
        {
            factory.ConnectionFailed(services::ClientConnectionObserverFactoryWithNameResolver::nameLookupFailed);
        }));
    EXPECT_CALL(clientObserverFactory, ConnectionFailed(services::ClientConnectionObserverFactoryWithNameResolver::nameLookupFailed));
    tlsNetworkClient.Connect(clientObserverFactory);

    EXPECT_CALL(network, Connect(testing::_));
    tlsNetworkClient.Connect(clientObserverFactory);

    EXPECT_CALL(network, CancelConnect(testing::_));
    tlsNetworkClient.CancelConnect(clientObserverFactory);
}

TEST_F(ConnectionWithNameResolverMbedTlsTest, client_reconnecting_from_a_synchronous_failure_is_forwarded_once_the_connector_is_freed)
{
    services::ConnectionFactoryWithNameResolverMbedTls::WithMaxConnectionsListenersAndConnectors<2, 1> tlsNetworkClient(network, clientCertificates, randomDataGenerator);
    testing::StrictMock<services::ClientConnectionObserverFactoryWithNameResolverMock> secondObserverFactory;
    testing::InSequence sequence;

    EXPECT_CALL(network, Connect(testing::_)).WillOnce(testing::Invoke([](services::ClientConnectionObserverFactoryWithNameResolver& factory)
        {
            factory.ConnectionFailed(services::ClientConnectionObserverFactoryWithNameResolver::refused);
        }));
    EXPECT_CALL(clientObserverFactory, ConnectionFailed(services::ClientConnectionObserverFactoryWithNameResolver::refused)).WillOnce(testing::InvokeWithoutArgs([&]()
        {
            tlsNetworkClient.Connect(secondObserverFactory);
        }));
    EXPECT_CALL(network, Connect(testing::_));
    tlsNetworkClient.Connect(clientObserverFactory);

    EXPECT_CALL(network, CancelConnect(testing::_));
    tlsNetworkClient.CancelConnect(secondObserverFactory);
}

TEST_F(ConnectionWithNameResolverMbedTlsTest, create_connection)
{
    services::ConnectionFactoryWithNameResolverMbedTls::WithMaxConnectionsListenersAndConnectors<2, 1> tlsNetworkClient(network, clientCertificates, randomDataGenerator);
    EXPECT_CALL(clientObserverFactory, Port()).WillOnce(testing::Return(1234));
    EXPECT_CALL(clientObserverFactory, Hostname()).WillRepeatedly(testing::Return("something"));
    infra::SharedOptional<services::ConnectionObserverStub> observer1;

    EXPECT_CALL(network, Connect(testing::_)).WillOnce(testing::Invoke([this](services::ClientConnectionObserverFactoryWithNameResolver& clientObserverFactory)
        {
            EXPECT_EQ("something", clientObserverFactory.Hostname());
            EXPECT_EQ(1234, clientObserverFactory.Port());
            connection.emplace();
            EXPECT_CALL(*connection, RequestSendStream(0));
            EXPECT_CALL(*connection, MaxSendStreamSize).WillOnce(testing::Return(0));
            clientObserverFactory.ConnectionEstablished([this](infra::SharedPtr<services::ConnectionObserver> observer)
                {
                    connection->Attach(observer);
                });
        }));

    EXPECT_CALL(clientObserverFactory, ConnectionEstablished(testing::_)).WillOnce(testing::Invoke([this, &observer1](infra::AutoResetFunction<void(infra::SharedPtr<services::ConnectionObserver> client)>&& createdClient)
        {
            createdClient(observer1.Emplace());
        }));

    tlsNetworkClient.Connect(clientObserverFactory);

    ExecuteAllActions();
    EXPECT_CALL(*connection, AbortAndDestroy).WillOnce(testing::Invoke([this]()
        {
            connection.reset();
        }));
    observer1->Subject().AbortAndDestroy();
}

TEST_F(ConnectionWithNameResolverMbedTlsTest, reopen_connection)
{
    services::ConnectionFactoryWithNameResolverMbedTls::WithMaxConnectionsListenersAndConnectors<2, 1> tlsNetworkClient(network, clientCertificates, randomDataGenerator);
    EXPECT_CALL(clientObserverFactory, Port()).WillRepeatedly(testing::Return(1234));
    EXPECT_CALL(clientObserverFactory, Hostname()).WillRepeatedly(testing::Return("something"));
    infra::SharedOptional<services::ConnectionObserverStub> observer1;

    EXPECT_CALL(network, Connect(testing::_)).WillOnce(testing::Invoke([this](services::ClientConnectionObserverFactoryWithNameResolver& clientObserverFactory)
        {
            EXPECT_EQ("something", clientObserverFactory.Hostname());
            EXPECT_EQ(1234, clientObserverFactory.Port());
            connection.emplace();
            EXPECT_CALL(*connection, RequestSendStream(0));
            EXPECT_CALL(*connection, MaxSendStreamSize).WillOnce(testing::Return(0));
            clientObserverFactory.ConnectionEstablished([this](infra::SharedPtr<services::ConnectionObserver> observer)
                {
                    connection->Attach(observer);
                });
        }));

    EXPECT_CALL(clientObserverFactory, ConnectionEstablished(testing::_)).WillOnce(testing::Invoke([this, &observer1](infra::AutoResetFunction<void(infra::SharedPtr<services::ConnectionObserver> client)>&& createdClient)
        {
            createdClient(observer1.Emplace());
        }));

    tlsNetworkClient.Connect(clientObserverFactory);

    ExecuteAllActions();
    EXPECT_CALL(*connection, AbortAndDestroy).WillOnce(testing::Invoke([this]()
        {
            connection.reset();
        }));
    observer1->Subject().AbortAndDestroy();

    EXPECT_CALL(network, Connect(testing::_)).WillOnce(testing::Invoke([this](services::ClientConnectionObserverFactoryWithNameResolver& clientObserverFactory)
        {
            EXPECT_EQ("something", clientObserverFactory.Hostname());
            EXPECT_EQ(1234, clientObserverFactory.Port());
            connection.emplace();
            EXPECT_CALL(*connection, RequestSendStream(0));
            EXPECT_CALL(*connection, MaxSendStreamSize).WillOnce(testing::Return(0));
            clientObserverFactory.ConnectionEstablished([this](infra::SharedPtr<services::ConnectionObserver> observer)
                {
                    connection->Attach(observer);
                });
        }));

    EXPECT_CALL(clientObserverFactory, ConnectionEstablished(testing::_)).WillOnce(testing::Invoke([this, &observer1](infra::AutoResetFunction<void(infra::SharedPtr<services::ConnectionObserver> client)>&& createdClient)
        {
            createdClient(observer1.Emplace());
        }));

    tlsNetworkClient.Connect(clientObserverFactory);

    ExecuteAllActions();

    EXPECT_CALL(*connection, AbortAndDestroy).WillOnce(testing::Invoke([this]()
        {
            connection.reset();
        }));
    observer1->Subject().AbortAndDestroy();
}

TEST_F(ConnectionWithNameResolverMbedTlsTest, persistent_session_reopen_connection)
{
    infra::BoundedVector<network::MbedTlsPersistedSession>::WithMaxSize<1> stores;
    testing::StrictMock<services::ConfigurationStoreInterfaceMock> configInterface;
    services::ConfigurationStoreAccess<infra::BoundedVector<network::MbedTlsPersistedSession>> configStore{ configInterface, stores };
    services::Sha256MbedTls sha256;
    services::MbedTlsSessionHasher mbedTlsHasher{ sha256 };
    services::MbedTlsSessionStoragePersistent::WithMaxSize<1> persistentStorage{ configStore, mbedTlsHasher };

    services::ConnectionFactoryWithNameResolverMbedTls::CustomSessionStorageWithMaxConnectionsListenersAndConnectors<2, 1> tlsNetworkClient(persistentStorage, network, clientCertificates, randomDataGenerator);
    EXPECT_CALL(clientObserverFactory, Port()).WillRepeatedly(testing::Return(1234));
    EXPECT_CALL(clientObserverFactory, Hostname()).WillRepeatedly(testing::Return("something"));
    infra::SharedOptional<services::ConnectionObserverStub> observer1;

    EXPECT_CALL(network, Connect(testing::_)).WillOnce(testing::Invoke([this](services::ClientConnectionObserverFactoryWithNameResolver& clientObserverFactory)
        {
            EXPECT_EQ("something", clientObserverFactory.Hostname());
            EXPECT_EQ(1234, clientObserverFactory.Port());
            connection.emplace();
            EXPECT_CALL(*connection, RequestSendStream(0));
            EXPECT_CALL(*connection, MaxSendStreamSize).WillOnce(testing::Return(0));
            clientObserverFactory.ConnectionEstablished([this](infra::SharedPtr<services::ConnectionObserver> observer)
                {
                    connection->Attach(observer);
                });
        }));

    EXPECT_CALL(clientObserverFactory, ConnectionEstablished(testing::_)).WillOnce(testing::Invoke([this, &observer1](infra::AutoResetFunction<void(infra::SharedPtr<services::ConnectionObserver> client)>&& createdClient)
        {
            createdClient(observer1.Emplace());
        }));

    tlsNetworkClient.Connect(clientObserverFactory);

    ExecuteAllActions();
    EXPECT_CALL(*connection, AbortAndDestroy).WillOnce(testing::Invoke([this]()
        {
            connection.reset();
        }));
    observer1->Subject().AbortAndDestroy();

    EXPECT_CALL(network, Connect(testing::_)).WillOnce(testing::Invoke([this](services::ClientConnectionObserverFactoryWithNameResolver& clientObserverFactory)
        {
            EXPECT_EQ("something", clientObserverFactory.Hostname());
            EXPECT_EQ(1234, clientObserverFactory.Port());
            connection.emplace();
            EXPECT_CALL(*connection, RequestSendStream(0));
            EXPECT_CALL(*connection, MaxSendStreamSize).WillOnce(testing::Return(0));
            clientObserverFactory.ConnectionEstablished([this](infra::SharedPtr<services::ConnectionObserver> observer)
                {
                    connection->Attach(observer);
                });
        }));

    EXPECT_CALL(clientObserverFactory, ConnectionEstablished(testing::_)).WillOnce(testing::Invoke([this, &observer1](infra::AutoResetFunction<void(infra::SharedPtr<services::ConnectionObserver> client)>&& createdClient)
        {
            createdClient(observer1.Emplace());
        }));

    tlsNetworkClient.Connect(clientObserverFactory);

    ExecuteAllActions();

    EXPECT_CALL(*connection, AbortAndDestroy).WillOnce(testing::Invoke([this]()
        {
            connection.reset();
        }));
    observer1->Subject().AbortAndDestroy();
}

TEST_F(ConnectionWithNameResolverMbedTlsTest, persistent_session_minimal_memory_multi_host)
{
    infra::BoundedVector<network::MbedTlsPersistedSession>::WithMaxSize<1> stores;
    testing::StrictMock<services::ConfigurationStoreInterfaceMock> configInterface;
    services::ConfigurationStoreAccess<infra::BoundedVector<network::MbedTlsPersistedSession>> configStore{ configInterface, stores };
    services::Sha256MbedTls sha256;
    services::MbedTlsSessionHasher mbedTlsHasher{ sha256 };
    services::MbedTlsSessionStoragePersistent::WithMaxSize<1> persistentStorage{ configStore, mbedTlsHasher };

    services::ConnectionFactoryWithNameResolverMbedTls::CustomSessionStorageWithMaxConnectionsListenersAndConnectors<2, 1> tlsNetworkClient(persistentStorage, network, clientCertificates, randomDataGenerator);
    EXPECT_CALL(clientObserverFactory, Port()).WillRepeatedly(testing::Return(1234));
    EXPECT_CALL(clientObserverFactory, Hostname()).Times(2).WillRepeatedly(testing::Return("something"));
    infra::SharedOptional<services::ConnectionObserverStub> observer1;

    EXPECT_CALL(network, Connect(testing::_)).WillOnce(testing::Invoke([this](services::ClientConnectionObserverFactoryWithNameResolver& clientObserverFactory)
        {
            EXPECT_EQ("something", clientObserverFactory.Hostname());
            EXPECT_EQ(1234, clientObserverFactory.Port());
            connection.emplace();
            EXPECT_CALL(*connection, RequestSendStream(0));
            EXPECT_CALL(*connection, MaxSendStreamSize).WillOnce(testing::Return(0));
            clientObserverFactory.ConnectionEstablished([this](infra::SharedPtr<services::ConnectionObserver> observer)
                {
                    connection->Attach(observer);
                });
        }));

    EXPECT_CALL(clientObserverFactory, ConnectionEstablished(testing::_)).WillOnce(testing::Invoke([this, &observer1](infra::AutoResetFunction<void(infra::SharedPtr<services::ConnectionObserver> client)>&& createdClient)
        {
            createdClient(observer1.Emplace());
        }));

    tlsNetworkClient.Connect(clientObserverFactory);

    ExecuteAllActions();
    EXPECT_CALL(*connection, AbortAndDestroy).WillOnce(testing::Invoke([this]()
        {
            connection.reset();
        }));
    observer1->Subject().AbortAndDestroy();

    EXPECT_CALL(clientObserverFactory, Hostname()).WillRepeatedly(testing::Return("something2"));

    EXPECT_CALL(network, Connect(testing::_)).WillOnce(testing::Invoke([this](services::ClientConnectionObserverFactoryWithNameResolver& clientObserverFactory)
        {
            EXPECT_EQ("something2", clientObserverFactory.Hostname());
            EXPECT_EQ(1234, clientObserverFactory.Port());
            connection.emplace();
            EXPECT_CALL(*connection, RequestSendStream(0));
            EXPECT_CALL(*connection, MaxSendStreamSize).WillOnce(testing::Return(0));
            clientObserverFactory.ConnectionEstablished([this](infra::SharedPtr<services::ConnectionObserver> observer)
                {
                    connection->Attach(observer);
                });
        }));

    EXPECT_CALL(clientObserverFactory, ConnectionEstablished(testing::_)).WillOnce(testing::Invoke([this, &observer1](infra::AutoResetFunction<void(infra::SharedPtr<services::ConnectionObserver> client)>&& createdClient)
        {
            createdClient(observer1.Emplace());
        }));

    tlsNetworkClient.Connect(clientObserverFactory);

    ExecuteAllActions();

    EXPECT_CALL(*connection, AbortAndDestroy).WillOnce(testing::Invoke([this]()
        {
            connection.reset();
        }));
    observer1->Subject().AbortAndDestroy();
}

TEST(MbedTlsAdapterTest, RandomDataGenerator)
{
    hal::SynchronousRandomDataGeneratorGeneric randomDataGenerator;
    services::MbedTlsAdapter mbedtlsAdapter{ randomDataGenerator };
    EXPECT_THAT(mbedtlsAdapter.RandomDataGenerator(), testing::Ref(randomDataGenerator));
}
