#ifndef SERVICES_SESAME_CRYPTO_MBED_TLS_HPP
#define SERVICES_SESAME_CRYPTO_MBED_TLS_HPP

#include "infra/util/BoundedVector.hpp"
#include "mbedtls/pk.h"
#include "mbedtls/x509_crt.h"
#include "psa/crypto.h"
#include "services/util/SesameCrypto.hpp"

namespace services
{
    class EcSecP256r1DiffieHellmanMbedTls
        : public EcSecP256r1DiffieHellman
    {
    public:
        explicit EcSecP256r1DiffieHellmanMbedTls(hal::SynchronousRandomDataGenerator& randomDataGenerator);
        EcSecP256r1DiffieHellmanMbedTls(const EcSecP256r1DiffieHellmanMbedTls& other) = delete;
        EcSecP256r1DiffieHellmanMbedTls& operator=(const EcSecP256r1DiffieHellmanMbedTls& other) = delete;
        ~EcSecP256r1DiffieHellmanMbedTls();

        std::array<uint8_t, 65> PublicKey() const override;
        std::array<uint8_t, 32> SharedSecret(infra::ConstByteRange otherPublicKey) const override;

    private:
        psa_key_id_t key = PSA_KEY_ID_NULL;
    };

    class EcSecP256r1DsaSignerMbedTls
        : public EcSecP256r1DsaSigner
    {
    public:
        EcSecP256r1DsaSignerMbedTls(infra::ConstByteRange dsaCertificatePrivateKey, hal::SynchronousRandomDataGenerator& randomDataGenerator);
        EcSecP256r1DsaSignerMbedTls(const EcSecP256r1DsaSignerMbedTls& other) = delete;
        EcSecP256r1DsaSignerMbedTls& operator=(const EcSecP256r1DsaSignerMbedTls& other) = delete;
        ~EcSecP256r1DsaSignerMbedTls();

        std::pair<std::array<uint8_t, 32>, std::array<uint8_t, 32>> Sign(infra::ConstByteRange data) const override;

    private:
        psa_key_id_t key = PSA_KEY_ID_NULL;
    };

    class EcSecP256r1DsaVerifierMbedTls
        : public EcSecP256r1DsaVerifier
    {
    public:
        explicit EcSecP256r1DsaVerifierMbedTls(infra::ConstByteRange dsaPublicKey);
        EcSecP256r1DsaVerifierMbedTls(infra::ConstByteRange dsaCertificate, infra::ConstByteRange rootCaCertificate);
        EcSecP256r1DsaVerifierMbedTls(const EcSecP256r1DsaVerifierMbedTls& other) = delete;
        EcSecP256r1DsaVerifierMbedTls& operator=(const EcSecP256r1DsaVerifierMbedTls& other) = delete;
        ~EcSecP256r1DsaVerifierMbedTls();

        bool Verify(infra::ConstByteRange data, infra::ConstByteRange r, infra::ConstByteRange s) const override;

    private:
        void ImportPublicKey(const mbedtls_pk_context& publicKey);

    private:
        psa_key_id_t key = PSA_KEY_ID_NULL;
        bool valid = false;
    };

    class HmacDrbgSha256MbedTls
        : public HmacDrbgSha256
    {
    public:
        void Expand(infra::ConstByteRange seed, infra::ByteRange expandedMaterial) const override;
    };

    class AesGcmEncryptionMbedTls
        : public AesGcmEncryption
    {
    public:
        AesGcmEncryptionMbedTls();
        AesGcmEncryptionMbedTls(const AesGcmEncryptionMbedTls& other) = delete;
        AesGcmEncryptionMbedTls& operator=(const AesGcmEncryptionMbedTls& other) = delete;
        ~AesGcmEncryptionMbedTls();

        void EncryptWithKey(infra::ConstByteRange key) override;
        void DecryptWithKey(infra::ConstByteRange key) override;
        void Encrypt(infra::ConstByteRange iv, infra::ByteRange data) override;
        bool Decrypt(infra::ConstByteRange iv, infra::ByteRange data) override;

    private:
        void SetKey(infra::ConstByteRange key);

    private:
        psa_key_id_t key = PSA_KEY_ID_NULL;
    };

    namespace detail
    {
        struct MbedTlsEncryptors
        {
            AesGcmEncryptionMbedTls sendEncryption;
            AesGcmEncryptionMbedTls receiveEncryption;
        };
    };

    struct SesameSecuredMbedTlsEncryptors
        : private detail::MbedTlsEncryptors
        , AesGcmEncryptors
    {
        SesameSecuredMbedTlsEncryptors();
    };

    class EcSecP256r1PrivateKey
    {
    public:
        using DerEncoded = std::array<uint8_t, 121>;

        explicit EcSecP256r1PrivateKey(hal::SynchronousRandomDataGenerator& randomDataGenerator);
        explicit EcSecP256r1PrivateKey(infra::ConstByteRange key, hal::SynchronousRandomDataGenerator& randomDataGenerator);
        EcSecP256r1PrivateKey(const EcSecP256r1PrivateKey& other) = delete;
        EcSecP256r1PrivateKey& operator=(const EcSecP256r1PrivateKey& other) = delete;
        ~EcSecP256r1PrivateKey();

        infra::BoundedString::WithStorage<228> Pem() const;
        DerEncoded Der() const;
        const mbedtls_pk_context& Context() const;

    private:
        mbedtls_pk_context context;
    };

    class EcSecP256r1Certificate
    {
    public:
        EcSecP256r1Certificate(const EcSecP256r1PrivateKey& subjectKey, const char* subjectName, const EcSecP256r1PrivateKey& issuerKey, const char* issuerName, hal::SynchronousRandomDataGenerator& randomDataGenerator);
        EcSecP256r1Certificate(const EcSecP256r1Certificate& other) = delete;
        EcSecP256r1Certificate& operator=(const EcSecP256r1Certificate& other) = delete;
        ~EcSecP256r1Certificate();

        infra::BoundedString::WithStorage<512> Pem() const;
        infra::BoundedVector<uint8_t>::WithMaxSize<512> Der() const;

    private:
        mbedtls_x509write_cert dsaCertificate;
    };

    class EcSecP256r1PublicKey
    {
    public:
        using DerEncoded = std::array<uint8_t, 91>;

        EcSecP256r1PublicKey(const EcSecP256r1PrivateKey& privateKey, hal::SynchronousRandomDataGenerator& randomDataGenerator);
        EcSecP256r1PublicKey(const EcSecP256r1PublicKey& other) = delete;
        EcSecP256r1PublicKey& operator=(const EcSecP256r1PublicKey& other) = delete;
        ~EcSecP256r1PublicKey();

        DerEncoded Der() const;

    private:
        mbedtls_pk_context context;
    };
}

#endif
