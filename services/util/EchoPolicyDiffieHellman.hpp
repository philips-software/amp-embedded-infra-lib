#ifndef SERVICES_ECHO_POLICY_DIFFIE_HELLMAN_HPP
#define SERVICES_ECHO_POLICY_DIFFIE_HELLMAN_HPP

#include "generated/echo/SesameSecurity.pb.hpp"
#include "infra/util/ProxyCreator.hpp"
#include "services/util/EchoOnSesame.hpp"
#include "services/util/SesameCrypto.hpp"
#ifdef EMIL_USE_MBEDTLS
#include "services/util/SesameCryptoMbedTls.hpp"
#endif
#include "services/util/SesameSecured.hpp"

namespace services
{
#ifdef EMIL_USE_MBEDTLS
    struct CertificateAndPrivateKey
    {
        infra::BoundedVector<uint8_t>::WithMaxSize<512> certificate;
        EcSecP256r1PrivateKey::DerEncoded privateKey;
    };

    CertificateAndPrivateKey GenerateRootCertificate(hal::SynchronousRandomDataGenerator& randomDataGenerator);
    CertificateAndPrivateKey GenerateDeviceCertificate(const EcSecP256r1PrivateKey& issuerKey, hal::SynchronousRandomDataGenerator& randomDataGenerator);
#endif

    class EchoPolicyDiffieHellman
        : private EchoInitializationObserver
        , private EchoPolicy
        , private sesame_security::DiffieHellmanKeyEstablishment
        , private sesame_security::DiffieHellmanKeyEstablishmentProxy
    {
    public:
        struct KeyMaterial
        {
            infra::ConstByteRange dsaCertificate;
            infra::ConstByteRange dsaCertificatePrivateKey;
            infra::ConstByteRange rootCaCertificate;
        };

        struct Crypto
        {
            infra::CreatorBase<EcSecP256r1DiffieHellman, void()>& keyExchange;
            EcSecP256r1DsaSigner& signer;
            infra::CreatorBase<EcSecP256r1DsaVerifier, void(infra::ConstByteRange dsaCertificate, infra::ConstByteRange rootCaCertificate)>& verifier;
            HmacDrbgSha256& keyExpander;
            AesGcmEncryptors& encryptors;
            KeyMaterial keyMaterial;
        };

        struct Crypto
        {
            infra::CreatorBase<EcSecP256r1DiffieHellman, void()>& keyExchange;
            EcSecP256r1DsaSigner& signer;
            infra::CreatorBase<EcSecP256r1DsaVerifier, void(infra::ConstByteRange dsaCertificate, infra::ConstByteRange rootCaCertificate)>& verifier;
            HmacDrbgSha256& keyExpander;
            AesGcmEncryptors& encryptors;
            KeyMaterial keyMaterial;
        };

#ifdef EMIL_USE_MBEDTLS
        struct WithCryptoMbedTls;
#endif
#ifdef EMIL_USE_CUSTOM_CRYPTO
        struct WithCustomCrypto;
#endif

        EchoPolicyDiffieHellman(const Crypto& crypto, Echo& echo, EchoInitialization& echoInitialization, SesameSecured& secured);

    private:
        // Implementation of EchoInitializationObserver
        void Reset() override;
        void Initialized() override;

        // Implementation of EchoPolicy
        void RequestSend(ServiceProxy& proxy, const infra::Function<void(ServiceProxy& proxy)>& onRequest) override;
        void GrantingSend(ServiceProxy& proxy) override;
        bool PendingRequestSend(ServiceProxy& proxy) const override;
        void CancelRequestSend(ServiceProxy& proxy) override;

        virtual void KeyExchangeSuccessful();
        virtual void KeyExchangeFailed();

    private:
        // Implementation of DiffieHellmanKeyEstablishment
        void Exchange(infra::ConstByteRange otherPublicKey, infra::ConstByteRange signatureR, infra::ConstByteRange signatureS) override;
        void PresentCertificate(infra::ConstByteRange otherDsaCertificate) override;

        void ReQueueWaitingProxies();

        void Clean(infra::ByteRange material) const;

    private:
        SesameSecured& secured;
        const Crypto crypto;

        infra::Function<void(ServiceProxy& proxy)> onRequest;

        bool initializingKeys = true;
        bool busy = false;
        std::optional<std::pair<SesameSecured::KeyType, SesameSecured::IvType>> nextKeyPair;
        infra::IntrusiveList<ServiceProxy> waitingProxies;

        std::optional<infra::ProxyCreator<EcSecP256r1DiffieHellman, void()>> keyExchange;
        std::optional<infra::ProxyCreator<EcSecP256r1DsaVerifier, void(infra::ConstByteRange dsaCertificate, infra::ConstByteRange rootCaCertificate)>> verifier;
    };

#ifdef EMIL_USE_MBEDTLS
    namespace detail
    {
        struct CryptoMbedTls
        {
            CryptoMbedTls(infra::ConstByteRange privateKey, hal::SynchronousRandomDataGenerator& randomDataGenerator);

            infra::Creator<EcSecP256r1DiffieHellman, EcSecP256r1DiffieHellmanMbedTls, void()> keyExchange;
            EcSecP256r1DsaSignerMbedTls signer;
            infra::Creator<EcSecP256r1DsaVerifier, EcSecP256r1DsaVerifierMbedTls, void(infra::ConstByteRange dsaCertificate, infra::ConstByteRange rootCaCertificate)> verifier;
            HmacDrbgSha256MbedTls keyExpander;
            SesameSecuredMbedTlsEncryptors encryptors;
        };
    }

    struct CryptoMbedTls
        : private detail::CryptoMbedTls
        , EchoPolicyDiffieHellman::Crypto
    {
        CryptoMbedTls(EchoPolicyDiffieHellman::KeyMaterial keyMaterial, hal::SynchronousRandomDataGenerator& randomDataGenerator);
    };

    struct EchoPolicyDiffieHellman::WithCryptoMbedTls
        : private CryptoMbedTls
        , public EchoPolicyDiffieHellman
    {
        WithCryptoMbedTls(Echo& echo, EchoInitialization& echoInitialization, SesameSecured& secured, const EchoPolicyDiffieHellman::KeyMaterial& keyMaterial, hal::SynchronousRandomDataGenerator& randomDataGenerator);
    };
#endif
}

#endif
