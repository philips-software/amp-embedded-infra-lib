#include "services/network/ConnectionMbedTls.hpp"
#include "infra/event/EventDispatcherWithWeakPtr.hpp"
#include "infra/util/ReallyAssert.hpp"

extern "C"
{
#ifndef EMIL_HOST_BUILD
#ifdef MBEDTLS_PLATFORM_MS_TIME_ALT
#include "mbedtls/platform_time.h"

    mbedtls_ms_time_t mbedtls_ms_time(void)
    {
        return static_cast<mbedtls_ms_time_t>(std::chrono::duration_cast<std::chrono::milliseconds>(infra::Now().time_since_epoch()).count());
    }
#endif

#if defined(EMIL_MBEDTLS_CUSTOM_ENTROPY) and EMIL_MBEDTLS_CUSTOM_ENTROPY
#include "mbedtls/platform.h"

    int mbedtls_platform_get_entropy(psa_driver_get_entropy_flags_t flags, size_t* estimate_bits, unsigned char* output, size_t output_size)
    {
        if (flags != 0)
            return PSA_ERROR_NOT_SUPPORTED;

        really_assert(services::MbedTlsAdapter::InstanceSet());
        services::MbedTlsAdapter::Instance().RandomDataGenerator().GenerateRandomData(infra::ByteRange(output, output + output_size));
        *estimate_bits = 8 * output_size;

        return 0;
    }
#endif // EMIL_MBEDTLS_CUSTOM_ENTROPY

#endif
}

namespace services
{
    ConnectionMbedTls::ConnectionMbedTls(infra::AutoResetFunction<void(infra::SharedPtr<services::ConnectionObserver> connectionObserver)>&& createdObserver, CertificatesMbedTls& certificates,
        hal::SynchronousRandomDataGenerator& randomDataGenerator, const ParametersWorkaround& parameters)
        : createdObserver(std::move(createdObserver))
        , server(std::holds_alternative<ServerParameters>(parameters.parameters))
        , clientSession(std::holds_alternative<ClientParameters>(parameters.parameters) ? &std::get<ClientParameters>(parameters.parameters).session : nullptr)
        , receiveReader([this]()
              {
                  keepAliveForReader = nullptr;
              })
    {
        mbedtls_ssl_init(&sslContext);
        mbedtls_ssl_config_init(&sslConfig);
        mbedtls_ssl_conf_dbg(&sslConfig, StaticDebugWrapper, this);

        int result = mbedtls_ssl_config_defaults(&sslConfig, server ? MBEDTLS_SSL_IS_SERVER : MBEDTLS_SSL_IS_CLIENT, MBEDTLS_SSL_TRANSPORT_STREAM, MBEDTLS_SSL_PRESET_DEFAULT);
        assert(result == 0);
        mbedtls_ssl_conf_authmode(&sslConfig, GetAuthMode(parameters));

        certificates.Config(sslConfig);

        if (server)
            mbedtls_ssl_conf_session_cache(&sslConfig, &std::get<ServerParameters>(parameters.parameters).serverCache, mbedtls_ssl_cache_get, mbedtls_ssl_cache_set);

        if (!server)
        {
            // Without a hostname only the certificate chain is verified; SetHostname adds verification of the server name
            result = mbedtls_ssl_set_hostname(&sslContext, nullptr);
            assert(result == 0);

            // mbedTLS can only talk with itself if the client enables ALPN. ALPN requires at least one protocol.
            static const char* protos[] = { "http/1.1", nullptr };
            mbedtls_ssl_conf_alpn_protocols(&sslConfig, protos);
            // client configuration only
            mbedtls_ssl_conf_session_tickets(&sslConfig, MBEDTLS_SSL_SESSION_TICKETS_ENABLED);
#ifdef MBEDTLS_SSL_PROTO_TLS1_3
            mbedtls_ssl_conf_tls13_key_exchange_modes(&sslConfig,
                MBEDTLS_SSL_TLS1_3_KEY_EXCHANGE_MODE_EPHEMERAL |
                    MBEDTLS_SSL_TLS1_3_KEY_EXCHANGE_MODE_PSK_EPHEMERAL);
#endif
        }
    }

    void ConnectionMbedTls::InitTls()
    {
        int result = mbedtls_ssl_setup(&sslContext, &sslConfig);
        if (result != 0)
        {
            TlsInitFailure(result);
            Abort();
        }
        else
        {
            if (!server && clientSession->IsObtained())
            {
                result = clientSession->SetSession(&sslContext);
                assert(result == 0);
            }

            mbedtls_ssl_set_bio(&sslContext, this, &ConnectionMbedTls::StaticSslSend, &ConnectionMbedTls::StaticSslReceive, nullptr);

#if defined(MBEDTLS_SSL_ASYNC_PRIVATE)
            mbedtls_ssl_set_user_data_p(&sslContext, this);
#endif

            TryAllocateEncryptedSendStream();
        }
    }

    int ConnectionMbedTls::GetAuthMode(const ParametersWorkaround& parameters) const
    {
        auto certificateValidation = server ? std::get<ServerParameters>(parameters.parameters).certificateValidation : std::get<ClientParameters>(parameters.parameters).certificateValidation;

        switch (certificateValidation)
        {
            case CertificateValidation::Default:
                return server ? MBEDTLS_SSL_VERIFY_NONE : MBEDTLS_SSL_VERIFY_REQUIRED;
            case CertificateValidation::Disabled:
                return MBEDTLS_SSL_VERIFY_NONE;
            case CertificateValidation::Enabled:
                return MBEDTLS_SSL_VERIFY_REQUIRED;
            default:
                std::abort();
        }
    }

    ConnectionMbedTls::~ConnectionMbedTls()
    {
        encryptedSendWriter = nullptr;

        if (!destructed)
        {
            mbedtls_ssl_free(&sslContext);
            mbedtls_ssl_config_free(&sslConfig);
        }
    }

    void ConnectionMbedTls::CreatedObserver(infra::SharedPtr<services::ConnectionObserver> connectionObserver)
    {
        if (connectionObserver != nullptr)
        {
            createdObserver(SharedFromThis());
            Attach(connectionObserver);
            if (aborting)
                Observer().Abort();
            else if (closing)
                Observer().Close();
        }
        else
            createdObserver(nullptr);
    }

    void ConnectionMbedTls::SendStreamAvailable(infra::SharedPtr<infra::StreamWriter>&& writer)
    {
        encryptedSendWriter = writer;
        TrySend();
    }

    void ConnectionMbedTls::DataReceived()
    {
#if defined(MBEDTLS_SSL_ASYNC_PRIVATE)
        if (tlsFailed || destructed)
            return;

        if (asynchronousOperationPending)
        {
            receivePending = true;
            return;
        }
#endif

        std::size_t startSize = receiveBuffer.size();

        while (!receiveBuffer.full())
        {
            std::size_t newBufferStart = receiveBuffer.size();
            receiveBuffer.resize(receiveBuffer.max_size());
            infra::ByteRange buffer = receiveBuffer.contiguous_range(receiveBuffer.begin() + newBufferStart);

            sslReceiveProvidedData = false;
            int result = mbedtls_ssl_read(&sslContext, buffer.begin(), buffer.size());
#if defined(MBEDTLS_SSL_ASYNC_PRIVATE)
            if (result == MBEDTLS_ERR_SSL_ASYNC_IN_PROGRESS)
            {
                receiveBuffer.resize(newBufferStart);
                asynchronousOperationPending = true;
                receivePending = true;
                break;
            }
#endif
            if (result == MBEDTLS_ERR_SSL_WANT_WRITE || result == MBEDTLS_ERR_SSL_WANT_READ)
            {
                receiveBuffer.resize(newBufferStart);
                if (result == MBEDTLS_ERR_SSL_WANT_READ && sslReceiveProvidedData)
                    continue;
                break;
            }
            else if (result == MBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY)
            {
                receiveBuffer.resize(newBufferStart);
                break;
            }
#ifdef MBEDTLS_SSL_PROTO_TLS1_3
            else if (!server && result == MBEDTLS_ERR_SSL_RECEIVED_NEW_SESSION_TICKET)
            {
                result = clientSession->GetSession(&sslContext);
                clientSession->Obtained();
                assert(result == 0);

                receiveBuffer.resize(newBufferStart);
            }
#endif
            else if (result == MBEDTLS_ERR_SSL_BAD_INPUT_DATA) // Precondition failure
            {
                TlsReadFailure(result);
                std::abort();
            }
            else if (result < 0)
            {
#if defined(MBEDTLS_SSL_ASYNC_PRIVATE)
                tlsFailed = true;
#endif
                encryptedSendWriter = nullptr;
                TlsReadFailure(result);
                ConnectionObserver::Subject().AbortAndDestroy();
                return;
            }
            else
                receiveBuffer.resize(newBufferStart + static_cast<std::size_t>(result));
        }

        if (receiveBuffer.size() != startSize && Connection::IsAttached())
            Observer().DataReceived();
    }

    void ConnectionMbedTls::Attached()
    {
        InitTls();
    }

    void ConnectionMbedTls::Detaching()
    {
        encryptedSendWriter = nullptr;

        mbedtls_ssl_free(&sslContext);
        mbedtls_ssl_config_free(&sslConfig);
        destructed = true;

        ConnectionWithHostname::Detach();
    }

#if defined(MBEDTLS_SSL_ASYNC_PRIVATE)
    infra::WeakPtr<ConnectionMbedTls> ConnectionMbedTls::FromTlsContext(mbedtls_ssl_context& context)
    {
        auto* connection = static_cast<ConnectionMbedTls*>(mbedtls_ssl_get_user_data_p(&context));
        really_assert(connection != nullptr);
        return connection->WeakFromThis();
    }

    void ConnectionMbedTls::ResumeHandshake()
    {
        if (destructed || !asynchronousOperationPending)
            return;

        asynchronousOperationPending = false;
        TrySend();
        if (!destructed && !tlsFailed && !asynchronousOperationPending && receivePending)
        {
            receivePending = false;
            DataReceived();
        }
    }
#endif

    void ConnectionMbedTls::Close()
    {
        if (Connection::IsAttached())
            Observer().Close();
        else
            closing = true;
    }

    void ConnectionMbedTls::Abort()
    {
        if (Connection::IsAttached())
            Observer().Abort();
        else
            aborting = true;
    }

    void ConnectionMbedTls::RequestSendStream(std::size_t sendSize)
    {
        assert(requestedSendSize == 0);
        really_assert(sendSize != 0 && sendSize <= MaxSendStreamSize());
        requestedSendSize = sendSize;
        TryAllocateSendStream();
    }

    std::size_t ConnectionMbedTls::MaxSendStreamSize() const
    {
        return sendBuffer.max_size();
    }

    infra::SharedPtr<infra::StreamReaderWithRewinding> ConnectionMbedTls::ReceiveStream()
    {
        keepAliveForReader = SharedFromThis();
        return receiveReader.Emplace(*this);
    }

    void ConnectionMbedTls::AckReceived()
    {
        receiveReader->ConsumeRead();

        infra::EventDispatcherWithWeakPtr::Instance().Schedule([](const infra::SharedPtr<ConnectionMbedTls>& object)
            {
                object->DataReceived();
            },
            SharedFromThis());
    }

    void ConnectionMbedTls::CloseAndDestroy()
    {
        encryptedSendWriter = nullptr;
        ConnectionObserver::Subject().CloseAndDestroy();
    }

    void ConnectionMbedTls::AbortAndDestroy()
    {
        encryptedSendWriter = nullptr;
        ConnectionObserver::Subject().AbortAndDestroy();
    }

    void ConnectionMbedTls::SetHostname(infra::BoundedConstString hostname)
    {
        terminatedHostname = hostname;
        terminatedHostname.push_back(0);

        int result = mbedtls_ssl_set_hostname(&sslContext, terminatedHostname.data());
        assert(result == 0);
    }

    void ConnectionMbedTls::TlsInitFailure(int reason)
    {}

    void ConnectionMbedTls::TlsReadFailure(int reason)
    {}

    void ConnectionMbedTls::TlsWriteFailure(int reason)
    {}

    void ConnectionMbedTls::TlsLog(int level, const char* file, int line, const char* message)
    {}

    void ConnectionMbedTls::TryAllocateSendStream()
    {
        if (!sending && requestedSendSize != 0)
        {
            assert(streamWriter.Allocatable());
            auto requestedSize = requestedSendSize;

            infra::EventDispatcherWithWeakPtr::Instance().Schedule([requestedSize](const infra::SharedPtr<ConnectionMbedTls>& object)
                {
                    infra::SharedPtr<StreamWriterMbedTls> stream = object->streamWriter.Emplace(*object, static_cast<uint32_t>(requestedSize));
                    if (object->Connection::IsAttached())
                        object->Observer().SendStreamAvailable(std::move(stream));
                },
                SharedFromThis());

            requestedSendSize = 0;
        }
    }

    void ConnectionMbedTls::TryAllocateEncryptedSendStream()
    {
        encryptedSendStreamSize = ConnectionObserver::Subject().MaxSendStreamSize();
        ConnectionObserver::Subject().RequestSendStream(encryptedSendStreamSize);
    }

    int ConnectionMbedTls::StaticSslSend(void* context, const unsigned char* buffer, std::size_t size)
    {
        return reinterpret_cast<ConnectionMbedTls*>(context)->SslSend(infra::ConstByteRange(buffer, buffer + size));
    }

    int ConnectionMbedTls::StaticSslReceive(void* context, unsigned char* buffer, size_t size)
    {
        return reinterpret_cast<ConnectionMbedTls*>(context)->SslReceive(infra::ByteRange(buffer, buffer + size));
    }

    int ConnectionMbedTls::SslSend(infra::ConstByteRange buffer)
    {
        if (encryptedSendWriter && encryptedSendStreamSize != 0)
        {
            buffer = infra::Head(buffer, encryptedSendStreamSize);
            encryptedSendStreamSize -= buffer.size();
            infra::DataOutputStream::WithErrorPolicy stream(*encryptedSendWriter);
            stream << buffer;

            if (!buffer.empty() && !flushScheduled)
            {
                flushScheduled = true;
                infra::EventDispatcherWithWeakPtr::Instance().Schedule([](const infra::SharedPtr<ConnectionMbedTls>& object)
                    {
                        object->flushScheduled = false;
                        object->encryptedSendWriter = nullptr;
                        object->TryAllocateEncryptedSendStream();
                    },
                    SharedFromThis());
            }

            return buffer.size();
        }
        else
            return MBEDTLS_ERR_SSL_WANT_WRITE;
    }

    int ConnectionMbedTls::SslReceive(infra::ByteRange buffer)
    {
        infra::SharedPtr<infra::StreamReader> reader = ConnectionObserver::Subject().ReceiveStream();
        infra::DataInputStream::WithErrorPolicy stream(*reader);
        infra::ConstByteRange streamBuffer = stream.ContiguousRange(buffer.size());
        std::copy(streamBuffer.begin(), streamBuffer.end(), buffer.begin());
        ConnectionObserver::Subject().AckReceived();
        sslReceiveProvidedData = sslReceiveProvidedData || !streamBuffer.empty();

        if (!streamBuffer.empty())
        {
            infra::EventDispatcherWithWeakPtr::Instance().Schedule([](const infra::SharedPtr<ConnectionMbedTls>& object)
                {
                    object->TrySend();
                },
                SharedFromThis());
            return streamBuffer.size();
        }
        else
            return MBEDTLS_ERR_SSL_WANT_READ;
    }

    void ConnectionMbedTls::TrySend()
    {
#if defined(MBEDTLS_SSL_ASYNC_PRIVATE)
        if (tlsFailed || asynchronousOperationPending)
            return;
#endif

        while (!destructed && (initialHandshake || sending))
        {
            infra::ConstByteRange range = infra::MakeRange(sendBuffer);
            int result = initialHandshake
                             ? mbedtls_ssl_handshake(&sslContext)
                             : mbedtls_ssl_write(&sslContext, range.begin(), range.size());
#if defined(MBEDTLS_SSL_ASYNC_PRIVATE)
            if (result == MBEDTLS_ERR_SSL_ASYNC_IN_PROGRESS)
            {
                asynchronousOperationPending = true;
                return;
            }
#endif
            if (result == MBEDTLS_ERR_SSL_WANT_WRITE || result == MBEDTLS_ERR_SSL_WANT_READ)
                return;
            else if (result == MBEDTLS_ERR_SSL_BAD_INPUT_DATA) // Precondition failure
            {
                TlsWriteFailure(result);
                std::abort();
            }
#ifdef MBEDTLS_SSL_PROTO_TLS1_3
            else if (!server && result == MBEDTLS_ERR_SSL_RECEIVED_NEW_SESSION_TICKET)
            {
                result = clientSession->GetSession(&sslContext);
                clientSession->Obtained();
                assert(result == 0);
            }
#endif
            else if (result < 0)
            {
#if defined(MBEDTLS_SSL_ASYNC_PRIVATE)
                tlsFailed = true;
#endif
                encryptedSendWriter = nullptr;
                TlsWriteFailure(result);
                // Since TrySend may be invoked from the destructor of StreamWriterMbedTls, and since ConnectionMbedTls holds the storage of that stream writer,
                // we may not directly abort the connection here, since that would result in the stream writer not being able to be deallocted.
                // Instead, schedule the abort.
                infra::EventDispatcherWithWeakPtr::Instance().Schedule([](const infra::SharedPtr<ConnectionMbedTls>& object)
                    {
                        object->ConnectionObserver::Subject().AbortAndDestroy();
                    },
                    SharedFromThis());
                return;
            }
            else if (initialHandshake)
            {
                initialHandshake = false;

                if (!server)
                {
                    if (!clientSession->IsObtained())
                        clientSession->Reinitialize();

                    result = clientSession->GetSession(&sslContext);
                    clientSession->Obtained();
                    assert(result == 0);
                }
            }
            else
            {
                sendBuffer.erase(sendBuffer.begin(), sendBuffer.begin() + result);
                if (sendBuffer.empty())
                    sending = false;
                if (static_cast<std::size_t>(result) < range.size())
                    break;
            }
        }

        TryAllocateSendStream();
    }

    void ConnectionMbedTls::StaticDebugWrapper(void* context, int level, const char* file, int line, const char* message)
    {
        reinterpret_cast<ConnectionMbedTls*>(context)->TlsLog(level, file, line, message);
    }

    ConnectionMbedTls::StreamWriterMbedTls::StreamWriterMbedTls(ConnectionMbedTls& connection, uint32_t size)
        : infra::LimitedStreamWriter::WithOutput<infra::BoundedVectorStreamWriter>(std::in_place, connection.sendBuffer, size)
        , connection(connection)
    {}

    ConnectionMbedTls::StreamWriterMbedTls::~StreamWriterMbedTls()
    {
        connection.sending = true;
        connection.TrySend();
    }

    ConnectionMbedTls::StreamReaderMbedTls::StreamReaderMbedTls(ConnectionMbedTls& connection)
        : infra::BoundedDequeInputStreamReader(connection.receiveBuffer)
        , connection(connection)
    {}

    void ConnectionMbedTls::StreamReaderMbedTls::ConsumeRead()
    {
        connection.receiveBuffer.erase(connection.receiveBuffer.begin(), connection.receiveBuffer.begin() + ConstructSaveMarker());
        Rewind(0);
    }

    ConnectionMbedTlsListener::ConnectionMbedTlsListener(AllocatorConnectionMbedTls& allocator, ServerConnectionObserverFactory& factory, CertificatesMbedTls& certificates, hal::SynchronousRandomDataGenerator& randomDataGenerator, mbedtls_ssl_cache_context& serverCache, ConnectionMbedTls::CertificateValidation certificateValidation)
        : allocator(allocator)
        , factory(factory)
        , certificates(certificates)
        , randomDataGenerator(randomDataGenerator)
        , serverCache(serverCache)
        , certificateValidation(certificateValidation)
    {}

    void ConnectionMbedTlsListener::ConnectionAccepted(infra::AutoResetFunction<void(infra::SharedPtr<services::ConnectionObserver> connectionObserver)>&& createdObserver, services::IPAddress address)
    {
        infra::AutoResetFunction<void(infra::SharedPtr<services::ConnectionObserver> connectionObserver)> creationFailed = createdObserver.Clone();
        infra::SharedPtr<ConnectionMbedTls> connection = allocator.Allocate(std::move(createdObserver), certificates, randomDataGenerator, { ConnectionMbedTls::ServerParameters{ serverCache, certificateValidation } });
        if (connection)
        {
            factory.ConnectionAccepted([connection](infra::SharedPtr<services::ConnectionObserver> connectionObserver)
                {
                    connection->CreatedObserver(connectionObserver);
                },
                address);
        }
        else
            creationFailed(nullptr);
    }

    void ConnectionMbedTlsListener::SetListener(infra::SharedPtr<void> listener)
    {
        this->listener = listener;
    }

    ConnectionMbedTlsConnector::ConnectionMbedTlsConnector(ConnectionFactoryMbedTls& factory, ConnectionFactory& networkFactory, ClientConnectionObserverFactory& clientFactory)
        : factory(factory)
        , networkFactory(networkFactory)
        , clientFactory(clientFactory)
    {}

    IPAddress ConnectionMbedTlsConnector::Address() const
    {
        return clientFactory.Address();
    }

    uint16_t ConnectionMbedTlsConnector::Port() const
    {
        return clientFactory.Port();
    }

    void ConnectionMbedTlsConnector::ConnectionEstablished(infra::AutoResetFunction<void(infra::SharedPtr<services::ConnectionObserver> connectionObserver)>&& createdObserver)
    {
        infra::AutoResetFunction<void(infra::SharedPtr<services::ConnectionObserver> connectionObserver)> creationFailed = createdObserver.Clone();
        infra::SharedPtr<ConnectionMbedTls> connection = factory.Allocate(std::move(createdObserver), clientFactory.Address());
        if (connection)
        {
            clientFactory.ConnectionEstablished([connection](infra::SharedPtr<services::ConnectionObserver> connectionObserver)
                {
                    connection->CreatedObserver(connectionObserver);
                });

            factory.Remove(*this);
        }
        else
        {
            ConnectionFailed(ConnectFailReason::connectionAllocationFailed);
            creationFailed(nullptr);
        }
    }

    void ConnectionMbedTlsConnector::ConnectionFailed(ConnectFailReason reason)
    {
        clientFactory.ConnectionFailed(reason);
        factory.Remove(*this);
    }

    void ConnectionMbedTlsConnector::CancelConnect()
    {
        networkFactory.CancelConnect(*this);
    }

    ConnectionMbedTlsConnectorWithNameResolver::ConnectionMbedTlsConnectorWithNameResolver(ConnectionFactoryWithNameResolverMbedTls& factory, ConnectionFactoryWithNameResolver& networkFactory, ClientConnectionObserverFactoryWithNameResolver& clientFactory)
        : factory(factory)
        , networkFactory(networkFactory)
        , clientFactory(clientFactory)
    {}

    infra::BoundedConstString ConnectionMbedTlsConnectorWithNameResolver::Hostname() const
    {
        return clientFactory.Hostname();
    }

    uint16_t ConnectionMbedTlsConnectorWithNameResolver::Port() const
    {
        return clientFactory.Port();
    }

    void ConnectionMbedTlsConnectorWithNameResolver::ConnectionEstablished(infra::AutoResetFunction<void(infra::SharedPtr<services::ConnectionObserver> connectionObserver)>&& createdObserver)
    {
        infra::AutoResetFunction<void(infra::SharedPtr<services::ConnectionObserver> connectionObserver)> creationFailed = createdObserver.Clone();
        infra::SharedPtr<ConnectionMbedTls> connection = factory.Allocate(std::move(createdObserver), clientFactory.Hostname());
        if (connection)
        {
            connection->SetHostname(clientFactory.Hostname());
            clientFactory.ConnectionEstablished([connection](infra::SharedPtr<services::ConnectionObserver> connectionObserver)
                {
                    connection->CreatedObserver(connectionObserver);
                });

            factory.Remove(*this);
        }
        else
        {
            ConnectionFailed(ConnectFailReason::connectionAllocationFailed);
            creationFailed(nullptr);
        }
    }

    void ConnectionMbedTlsConnectorWithNameResolver::ConnectionFailed(ConnectFailReason reason)
    {
        clientFactory.ConnectionFailed(reason);
        factory.Remove(*this);
    }

    void ConnectionMbedTlsConnectorWithNameResolver::CancelConnect()
    {
        networkFactory.CancelConnect(*this);
    }

    ConnectionFactoryMbedTls::ConnectionFactoryMbedTls(AllocatorConnectionMbedTls& connectionAllocator,
        AllocatorConnectionMbedTlsListener& listenerAllocator, infra::BoundedList<ConnectionMbedTlsConnector>& connectors, MbedTlsSessionStorage& sessionStorage,
        ConnectionFactory& factory, CertificatesMbedTls& certificates, hal::SynchronousRandomDataGenerator& randomDataGenerator, ConnectionMbedTls::CertificateValidation certificateValidation)
        : connectionAllocator(connectionAllocator)
        , listenerAllocator(listenerAllocator)
        , sessionStorage(sessionStorage)
        , connectors(connectors)
        , factory(factory)
        , certificates(certificates)
        , randomDataGenerator(randomDataGenerator)
        , certificateValidation(certificateValidation)
    {
        mbedtls_ssl_cache_init(&serverCache);
    }

    ConnectionFactoryMbedTls::~ConnectionFactoryMbedTls()
    {
        mbedtls_ssl_cache_free(&serverCache);
    }

    infra::SharedPtr<void> ConnectionFactoryMbedTls::Listen(uint16_t port, ServerConnectionObserverFactory& connectionObserverFactory, IPVersions versions)
    {
        infra::SharedPtr<ConnectionMbedTlsListener> listener = listenerAllocator.Allocate(connectionAllocator, connectionObserverFactory, certificates,
            randomDataGenerator, serverCache, certificateValidation);

        if (listener)
        {
            infra::SharedPtr<void> networkListener = factory.Listen(port, *listener, versions);
            if (networkListener)
            {
                listener->SetListener(networkListener);
                return listener;
            }
        }

        return nullptr;
    }

    void ConnectionFactoryMbedTls::Connect(ClientConnectionObserverFactory& connectionObserverFactory)
    {
        waitingConnects.push_back(connectionObserverFactory);

        TryConnect();
    }

    void ConnectionFactoryMbedTls::CancelConnect(ClientConnectionObserverFactory& connectionObserverFactory)
    {
        if (waitingConnects.has_element(connectionObserverFactory))
            waitingConnects.erase(connectionObserverFactory);
        else
        {
            for (auto& connector : connectors)
                if (&connector.clientFactory == &connectionObserverFactory)
                {
                    connector.CancelConnect();
                    connectors.remove(connector);
                    return;
                }

            std::abort();
        }
    }

    infra::SharedPtr<ConnectionMbedTls> ConnectionFactoryMbedTls::Allocate(infra::AutoResetFunction<void(infra::SharedPtr<services::ConnectionObserver> connectionObserver)>&& createdObserver, IPAddress address)
    {
        auto savedSession = sessionStorage.GetSession(address);
        if (savedSession == nullptr)
        {
            if (sessionStorage.Full())
                session != nullptr ? sessionStorage.Invalidate(session) : sessionStorage.Clear();
            savedSession = sessionStorage.NewSession(address);
        }
        session = savedSession;
        previousAddress = address;

        return connectionAllocator.Allocate(std::move(createdObserver), certificates, randomDataGenerator, { ConnectionMbedTls::ClientParameters{ *session, certificateValidation } });
    }

    void ConnectionFactoryMbedTls::Remove(ConnectionMbedTlsConnector& connector)
    {
        connectors.remove(connector);

        TryConnect();
    }

    void ConnectionFactoryMbedTls::TryConnect()
    {
        if (!waitingConnects.empty() && !connectors.full())
        {
            auto& connectionObserverFactory = waitingConnects.front();
            waitingConnects.pop_front();

            connectors.emplace_back(*this, factory, connectionObserverFactory);
            factory.Connect(connectors.back());
        }
    }

    ConnectionFactoryWithNameResolverMbedTls::ConnectionFactoryWithNameResolverMbedTls(AllocatorConnectionMbedTls& connectionAllocator, infra::BoundedList<ConnectionMbedTlsConnectorWithNameResolver>& connectors, MbedTlsSessionStorage& sessionStorage,
        ConnectionFactoryWithNameResolver& factory, CertificatesMbedTls& certificates, hal::SynchronousRandomDataGenerator& randomDataGenerator, ConnectionMbedTls::CertificateValidation certificateValidation)
        : connectionAllocator(connectionAllocator)
        , connectors(connectors)
        , sessionStorage(sessionStorage)
        , factory(factory)
        , certificates(certificates)
        , randomDataGenerator(randomDataGenerator)
        , certificateValidation(certificateValidation)
    {
        mbedtls_ssl_cache_init(&serverCache);
    }

    ConnectionFactoryWithNameResolverMbedTls::~ConnectionFactoryWithNameResolverMbedTls()
    {
        mbedtls_ssl_cache_free(&serverCache);
    }

    void ConnectionFactoryWithNameResolverMbedTls::Connect(ClientConnectionObserverFactoryWithNameResolver& connectionObserverFactory)
    {
        waitingConnects.push_back(connectionObserverFactory);

        TryConnect();
    }

    void ConnectionFactoryWithNameResolverMbedTls::CancelConnect(ClientConnectionObserverFactoryWithNameResolver& connectionObserverFactory)
    {
        if (waitingConnects.has_element(connectionObserverFactory))
            waitingConnects.erase(connectionObserverFactory);
        else
        {
            for (auto& connector : connectors)
                if (&connector.clientFactory == &connectionObserverFactory)
                {
                    connector.CancelConnect();
                    connectors.remove(connector);
                    return;
                }

            std::abort();
        }
    }

    infra::SharedPtr<ConnectionMbedTls> ConnectionFactoryWithNameResolverMbedTls::Allocate(infra::AutoResetFunction<void(infra::SharedPtr<services::ConnectionObserver> connectionObserver)>&& createdObserver, infra::BoundedConstString hostname)
    {
        auto savedSession = sessionStorage.GetSession(hostname);

        if (savedSession == nullptr)
        {
            if (sessionStorage.Full())
                session != nullptr ? sessionStorage.Invalidate(session) : sessionStorage.Clear();
            savedSession = sessionStorage.NewSession(hostname);
        }

        session = savedSession;
        previousHostname = hostname;

        return connectionAllocator.Allocate(std::move(createdObserver), certificates, randomDataGenerator, { ConnectionMbedTls::ClientParameters{ *session, certificateValidation } });
    }

    void ConnectionFactoryWithNameResolverMbedTls::Remove(ConnectionMbedTlsConnectorWithNameResolver& connector)
    {
        connectors.remove(connector);

        TryConnect();
    }

    void ConnectionFactoryWithNameResolverMbedTls::TryConnect()
    {
        if (!waitingConnects.empty() && !connectors.full())
        {
            auto& connectionObserverFactory = waitingConnects.front();
            waitingConnects.pop_front();

            connectors.emplace_back(*this, factory, connectionObserverFactory);
            factory.Connect(connectors.back());
        }
    }

    ConnectionFactoryWithNameResolverForTls::ConnectionFactoryWithNameResolverForTls(ConnectionFactoryWithNameResolver& connectionFactoryWithNameResolver)
        : connectionFactoryWithNameResolver(connectionFactoryWithNameResolver)
    {}

    void ConnectionFactoryWithNameResolverForTls::Connect(ClientConnectionObserverFactoryWithNameResolver& factory)
    {
        waitingConnects.push_back(factory);
        TryConnect();
    }

    void ConnectionFactoryWithNameResolverForTls::CancelConnect(ClientConnectionObserverFactoryWithNameResolver& factory)
    {
        if (clientConnectionFactory == &factory)
        {
            connectionFactoryWithNameResolver.CancelConnect(*this);
            clientConnectionFactory = nullptr;
            TryConnect();
        }
        else
            waitingConnects.erase(factory);
    }

    infra::BoundedConstString ConnectionFactoryWithNameResolverForTls::Hostname() const
    {
        assert(clientConnectionFactory != nullptr);
        return clientConnectionFactory->Hostname();
    }

    uint16_t ConnectionFactoryWithNameResolverForTls::Port() const
    {
        assert(clientConnectionFactory != nullptr);
        return clientConnectionFactory->Port();
    }

    void ConnectionFactoryWithNameResolverForTls::ConnectionEstablished(infra::AutoResetFunction<void(infra::SharedPtr<services::ConnectionObserver> connectionObserver)>&& createdObserver)
    {
        assert(clientConnectionFactory != nullptr);
        hostname = Hostname(); // After ConnectionEstablished Hostname may not be invoked
        clientConnectionFactory->ConnectionEstablished([this, &createdObserver](infra::SharedPtr<services::ConnectionObserver> connectionObserver)
            {
                createdObserver(connectionObserver);
                if (connectionObserver->IsAttached())
                    static_cast<ConnectionWithHostname&>(connectionObserver->Subject()).SetHostname(hostname);
            });
        clientConnectionFactory = nullptr;
        TryConnect();
    }

    void ConnectionFactoryWithNameResolverForTls::ConnectionFailed(ConnectFailReason reason)
    {
        assert(clientConnectionFactory != nullptr);
        clientConnectionFactory->ConnectionFailed(reason);
        clientConnectionFactory = nullptr;
        TryConnect();
    }

    void ConnectionFactoryWithNameResolverForTls::TryConnect()
    {
        if (clientConnectionFactory == nullptr && !waitingConnects.empty())
        {
            clientConnectionFactory = &waitingConnects.front();
            waitingConnects.pop_front();
            connectionFactoryWithNameResolver.Connect(*this);
        }
    }

    MbedTlsAdapter::MbedTlsAdapter(hal::SynchronousRandomDataGenerator& randomDataGenerator)
        : randomDataGenerator(randomDataGenerator)
    {
        really_assert(psa_crypto_init() == PSA_SUCCESS);
    }

    hal::SynchronousRandomDataGenerator& MbedTlsAdapter::RandomDataGenerator() const
    {
        return randomDataGenerator;
    }
}
