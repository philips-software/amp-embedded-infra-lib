#include "services/util/SesameCryptoMbedTls.hpp"
#include "infra/util/ReallyAssert.hpp"
#include "mbedtls/md.h"
#include <algorithm>
#include <initializer_list>

namespace services
{
    namespace
    {
        constexpr psa_algorithm_t ecdsaAlgorithm = PSA_ALG_ECDSA(PSA_ALG_SHA_256);
        constexpr psa_algorithm_t hmacAlgorithm = PSA_ALG_HMAC(PSA_ALG_SHA_256);
        constexpr psa_key_type_t ecSecP256r1KeyPair = PSA_KEY_TYPE_ECC_KEY_PAIR(PSA_ECC_FAMILY_SECP_R1);
        constexpr psa_key_type_t ecSecP256r1PublicKey = PSA_KEY_TYPE_ECC_PUBLIC_KEY(PSA_ECC_FAMILY_SECP_R1);
        constexpr std::size_t ecSecP256r1Bits = 256;
        constexpr std::size_t hmacDrbgMaxRequest = 1024;

        void InitializePsaCrypto()
        {
            really_assert(psa_crypto_init() == PSA_SUCCESS);
        }

        psa_key_id_t ImportPkKey(const mbedtls_pk_context& pk, psa_key_usage_t usage, psa_key_type_t expectedType)
        {
            psa_key_attributes_t attributes = PSA_KEY_ATTRIBUTES_INIT;
            really_assert(mbedtls_pk_get_psa_attributes(&pk, usage, &attributes) == 0);
            really_assert(psa_get_key_type(&attributes) == expectedType && psa_get_key_bits(&attributes) == ecSecP256r1Bits);
            psa_set_key_algorithm(&attributes, ecdsaAlgorithm);

            psa_key_id_t key = PSA_KEY_ID_NULL;
            really_assert(mbedtls_pk_import_into_psa(&pk, &attributes, &key) == 0);
            return key;
        }

        std::array<uint8_t, 32> HmacSha256(infra::ConstByteRange key, std::initializer_list<infra::ConstByteRange> data)
        {
            psa_key_attributes_t attributes = PSA_KEY_ATTRIBUTES_INIT;
            psa_set_key_type(&attributes, PSA_KEY_TYPE_HMAC);
            psa_set_key_usage_flags(&attributes, PSA_KEY_USAGE_SIGN_MESSAGE);
            psa_set_key_algorithm(&attributes, hmacAlgorithm);

            psa_key_id_t keyId = PSA_KEY_ID_NULL;
            really_assert(psa_import_key(&attributes, key.begin(), key.size(), &keyId) == PSA_SUCCESS);

            psa_mac_operation_t operation = PSA_MAC_OPERATION_INIT;
            really_assert(psa_mac_sign_setup(&operation, keyId, hmacAlgorithm) == PSA_SUCCESS);
            for (auto part : data)
                really_assert(psa_mac_update(&operation, part.begin(), part.size()) == PSA_SUCCESS);

            std::array<uint8_t, 32> mac;
            std::size_t macLength = 0;
            really_assert(psa_mac_sign_finish(&operation, mac.data(), mac.size(), &macLength) == PSA_SUCCESS);
            psa_destroy_key(keyId);

            return mac;
        }

        bool IsAllowedCertificateDigest(mbedtls_md_type_t digest)
        {
            return digest == MBEDTLS_MD_SHA256 || digest == MBEDTLS_MD_SHA384 || digest == MBEDTLS_MD_SHA512;
        }
    }

    EcSecP256r1DiffieHellmanMbedTls::EcSecP256r1DiffieHellmanMbedTls(hal::SynchronousRandomDataGenerator& randomDataGenerator)
    {
        InitializePsaCrypto();

        psa_key_attributes_t attributes = PSA_KEY_ATTRIBUTES_INIT;
        psa_set_key_type(&attributes, ecSecP256r1KeyPair);
        psa_set_key_bits(&attributes, ecSecP256r1Bits);
        psa_set_key_usage_flags(&attributes, PSA_KEY_USAGE_DERIVE);
        psa_set_key_algorithm(&attributes, PSA_ALG_ECDH);
        really_assert(psa_generate_key(&attributes, &key) == PSA_SUCCESS);
    }

    EcSecP256r1DiffieHellmanMbedTls::~EcSecP256r1DiffieHellmanMbedTls()
    {
        psa_destroy_key(key);
    }

    std::array<uint8_t, 65> EcSecP256r1DiffieHellmanMbedTls::PublicKey() const
    {
        std::array<uint8_t, 65> result;
        std::size_t size = 0;
        really_assert(psa_export_public_key(key, result.data(), result.size(), &size) == PSA_SUCCESS);
        really_assert(size == result.size());
        return result;
    }

    std::array<uint8_t, 32> EcSecP256r1DiffieHellmanMbedTls::SharedSecret(infra::ConstByteRange otherPublicKey) const
    {
        std::array<uint8_t, 32> sharedSecret;
        std::size_t size = 0;
        really_assert(psa_raw_key_agreement(PSA_ALG_ECDH, key, otherPublicKey.begin(), otherPublicKey.size(), sharedSecret.data(), sharedSecret.size(), &size) == PSA_SUCCESS);
        really_assert(size == sharedSecret.size());
        return sharedSecret;
    }

    EcSecP256r1DsaSignerMbedTls::EcSecP256r1DsaSignerMbedTls(infra::ConstByteRange dsaCertificatePrivateKey, hal::SynchronousRandomDataGenerator& randomDataGenerator)
    {
        InitializePsaCrypto();

        mbedtls_pk_context dsaPrivateKeyContext;
        mbedtls_pk_init(&dsaPrivateKeyContext);
        really_assert(mbedtls_pk_parse_key(&dsaPrivateKeyContext, dsaCertificatePrivateKey.begin(), dsaCertificatePrivateKey.size(), nullptr, 0) == 0);
        key = ImportPkKey(dsaPrivateKeyContext, PSA_KEY_USAGE_SIGN_MESSAGE, ecSecP256r1KeyPair);
        mbedtls_pk_free(&dsaPrivateKeyContext);
    }

    EcSecP256r1DsaSignerMbedTls::~EcSecP256r1DsaSignerMbedTls()
    {
        psa_destroy_key(key);
    }

    std::pair<std::array<uint8_t, 32>, std::array<uint8_t, 32>> EcSecP256r1DsaSignerMbedTls::Sign(infra::ConstByteRange data) const
    {
        std::array<uint8_t, 64> signature;
        std::size_t size = 0;
        really_assert(psa_sign_message(key, ecdsaAlgorithm, data.begin(), data.size(), signature.data(), signature.size(), &size) == PSA_SUCCESS);
        really_assert(size == signature.size());

        std::pair<std::array<uint8_t, 32>, std::array<uint8_t, 32>> result;
        std::copy(signature.begin(), signature.begin() + 32, result.first.begin());
        std::copy(signature.begin() + 32, signature.end(), result.second.begin());
        return result;
    }

    EcSecP256r1DsaVerifierMbedTls::EcSecP256r1DsaVerifierMbedTls(infra::ConstByteRange dsaPublicKey)
        : valid(true) // No verification of root certificate is performed when directly given a public key
    {
        InitializePsaCrypto();

        mbedtls_pk_context publicKeyContext;
        mbedtls_pk_init(&publicKeyContext);
        really_assert(mbedtls_pk_parse_public_key(&publicKeyContext, dsaPublicKey.begin(), dsaPublicKey.size()) == 0);
        ImportPublicKey(publicKeyContext);
        mbedtls_pk_free(&publicKeyContext);
    }

    EcSecP256r1DsaVerifierMbedTls::EcSecP256r1DsaVerifierMbedTls(infra::ConstByteRange dsaCertificate, infra::ConstByteRange rootCaCertificate)
    {
        InitializePsaCrypto();

        mbedtls_x509_crt rootCertificate;
        mbedtls_x509_crt_init(&rootCertificate);
        really_assert(mbedtls_x509_crt_parse(&rootCertificate, rootCaCertificate.begin(), rootCaCertificate.size()) == 0);
        really_assert(mbedtls_pk_can_do_psa(&rootCertificate.pk, PSA_ALG_ECDSA(PSA_ALG_ANY_HASH), PSA_KEY_USAGE_VERIFY_HASH));

        mbedtls_x509_crt certificate;
        mbedtls_x509_crt_init(&certificate);
        really_assert(mbedtls_x509_crt_parse(&certificate, dsaCertificate.begin(), dsaCertificate.size()) == 0);

        std::array<uint8_t, MBEDTLS_MD_MAX_SIZE> hash;
        auto signatureMd = certificate.MBEDTLS_PRIVATE(sig_md);
        const mbedtls_md_info_t* mdInfo = mbedtls_md_info_from_type(signatureMd);
        valid = IsAllowedCertificateDigest(signatureMd) &&
                mdInfo != nullptr &&
                mbedtls_md(mdInfo, certificate.tbs.p, certificate.tbs.len, hash.data()) == 0 &&
                mbedtls_pk_verify(&rootCertificate.pk, signatureMd, hash.data(), mbedtls_md_get_size(mdInfo), certificate.MBEDTLS_PRIVATE(sig).p, certificate.MBEDTLS_PRIVATE(sig).len) == 0;

        ImportPublicKey(certificate.pk);

        mbedtls_x509_crt_free(&certificate);
        mbedtls_x509_crt_free(&rootCertificate);
    }

    EcSecP256r1DsaVerifierMbedTls::~EcSecP256r1DsaVerifierMbedTls()
    {
        psa_destroy_key(key);
    }

    bool EcSecP256r1DsaVerifierMbedTls::Verify(infra::ConstByteRange data, infra::ConstByteRange signatureR, infra::ConstByteRange signatureS) const
    {
        if (!valid || signatureR.size() > 32 || signatureS.size() > 32)
            return false;

        std::array<uint8_t, 64> signature{};
        std::copy(signatureR.begin(), signatureR.end(), signature.begin() + 32 - signatureR.size());
        std::copy(signatureS.begin(), signatureS.end(), signature.end() - signatureS.size());

        return psa_verify_message(key, ecdsaAlgorithm, data.begin(), data.size(), signature.data(), signature.size()) == PSA_SUCCESS;
    }

    void EcSecP256r1DsaVerifierMbedTls::ImportPublicKey(const mbedtls_pk_context& publicKey)
    {
        key = ImportPkKey(publicKey, PSA_KEY_USAGE_VERIFY_MESSAGE, ecSecP256r1PublicKey);
    }

    void HmacDrbgSha256MbedTls::Expand(infra::ConstByteRange seed, infra::ByteRange expandedMaterial) const
    {
        // HMAC_DRBG (NIST SP 800-90A) instantiated with the seed, followed by one generate request
        really_assert(expandedMaterial.size() <= hmacDrbgMaxRequest);
        InitializePsaCrypto();

        std::array<uint8_t, 32> k{};
        std::array<uint8_t, 32> v;
        v.fill(0x01);

        for (uint8_t separator = 0; separator != 2; ++separator)
        {
            k = HmacSha256(infra::MakeRange(k), { infra::MakeRange(v), infra::MakeConstByteRange(separator), seed });
            v = HmacSha256(infra::MakeRange(k), { infra::MakeRange(v) });
        }

        while (!expandedMaterial.empty())
        {
            v = HmacSha256(infra::MakeRange(k), { infra::MakeRange(v) });
            auto size = std::min(v.size(), expandedMaterial.size());
            std::copy(v.begin(), v.begin() + size, expandedMaterial.begin());
            expandedMaterial.pop_front(size);
        }
    }

    AesGcmEncryptionMbedTls::AesGcmEncryptionMbedTls()
    {
        InitializePsaCrypto();
    }

    AesGcmEncryptionMbedTls::~AesGcmEncryptionMbedTls()
    {
        psa_destroy_key(key);
    }

    void AesGcmEncryptionMbedTls::EncryptWithKey(infra::ConstByteRange key)
    {
        SetKey(key);
    }

    void AesGcmEncryptionMbedTls::DecryptWithKey(infra::ConstByteRange key)
    {
        SetKey(key);
    }

    void AesGcmEncryptionMbedTls::Encrypt(infra::ConstByteRange iv, infra::ByteRange data)
    {
        really_assert(data.size() >= blockSize);
        const auto payloadSize = data.size() - blockSize;
        std::size_t size = 0;
        really_assert(psa_aead_encrypt(key, PSA_ALG_GCM, iv.begin(), iv.size(), nullptr, 0, data.begin(), payloadSize, data.begin(), data.size(), &size) == PSA_SUCCESS);
        really_assert(size == data.size());
    }

    bool AesGcmEncryptionMbedTls::Decrypt(infra::ConstByteRange iv, infra::ByteRange data)
    {
        really_assert(data.size() >= blockSize);
        const auto payloadSize = data.size() - blockSize;
        std::size_t size = 0;
        auto result = psa_aead_decrypt(key, PSA_ALG_GCM, iv.begin(), iv.size(), nullptr, 0, data.begin(), data.size(), data.begin(), payloadSize, &size);
        really_assert(result == PSA_SUCCESS || result == PSA_ERROR_INVALID_SIGNATURE);
        return result == PSA_SUCCESS;
    }

    void AesGcmEncryptionMbedTls::SetKey(infra::ConstByteRange key)
    {
        psa_destroy_key(this->key);

        psa_key_attributes_t attributes = PSA_KEY_ATTRIBUTES_INIT;
        psa_set_key_type(&attributes, PSA_KEY_TYPE_AES);
        psa_set_key_bits(&attributes, key.size() * 8);
        psa_set_key_usage_flags(&attributes, PSA_KEY_USAGE_ENCRYPT | PSA_KEY_USAGE_DECRYPT);
        psa_set_key_algorithm(&attributes, PSA_ALG_GCM);
        really_assert(psa_import_key(&attributes, key.begin(), key.size(), &this->key) == PSA_SUCCESS);
    }

    SesameSecuredMbedTlsEncryptors::SesameSecuredMbedTlsEncryptors()
        : AesGcmEncryptors{ detail::MbedTlsEncryptors::sendEncryption, detail::MbedTlsEncryptors::receiveEncryption }
    {}

    EcSecP256r1PrivateKey::EcSecP256r1PrivateKey(hal::SynchronousRandomDataGenerator& randomDataGenerator)
    {
        InitializePsaCrypto();

        psa_key_attributes_t attributes = PSA_KEY_ATTRIBUTES_INIT;
        psa_set_key_type(&attributes, ecSecP256r1KeyPair);
        psa_set_key_bits(&attributes, ecSecP256r1Bits);
        psa_set_key_usage_flags(&attributes, PSA_KEY_USAGE_EXPORT);

        psa_key_id_t key = PSA_KEY_ID_NULL;
        really_assert(psa_generate_key(&attributes, &key) == PSA_SUCCESS);

        mbedtls_pk_init(&context);
        really_assert(mbedtls_pk_copy_from_psa(key, &context) == 0);
        psa_destroy_key(key);
    }

    EcSecP256r1PrivateKey::EcSecP256r1PrivateKey(infra::ConstByteRange key, hal::SynchronousRandomDataGenerator& randomDataGenerator)
    {
        InitializePsaCrypto();

        mbedtls_pk_init(&context);
        really_assert(mbedtls_pk_parse_key(&context, key.begin(), key.size(), nullptr, 0) == 0);
    }

    EcSecP256r1PrivateKey::~EcSecP256r1PrivateKey()
    {
        mbedtls_pk_free(&context);
    }

    infra::BoundedString::WithStorage<228> EcSecP256r1PrivateKey::Pem() const
    {
        infra::BoundedString::WithStorage<228> result(228, '\0');
        really_assert(mbedtls_pk_write_key_pem(&context, reinterpret_cast<unsigned char*>(result.data()), result.size()) == 0);
        really_assert(result.find('\0') == result.size() - 1);
        return result;
    }

    EcSecP256r1PrivateKey::DerEncoded EcSecP256r1PrivateKey::Der() const
    {
        DerEncoded result{};
        auto size = mbedtls_pk_write_key_der(&context, result.data(), result.size());
        really_assert(size == result.size());
        return result;
    }

    const mbedtls_pk_context& EcSecP256r1PrivateKey::Context() const
    {
        return context;
    }

    EcSecP256r1Certificate::EcSecP256r1Certificate(const EcSecP256r1PrivateKey& subjectKey, const char* subjectName, const EcSecP256r1PrivateKey& issuerKey, const char* issuerName, hal::SynchronousRandomDataGenerator& randomDataGenerator)
    {
        mbedtls_x509write_crt_init(&dsaCertificate);

        std::array<uint8_t, 16> serial;
        randomDataGenerator.GenerateRandomData(infra::MakeRange(serial));
        mbedtls_x509write_crt_set_version(&dsaCertificate, MBEDTLS_X509_CRT_VERSION_3);
        mbedtls_x509write_crt_set_serial_raw(&dsaCertificate, serial.data(), serial.size());
        mbedtls_x509write_crt_set_md_alg(&dsaCertificate, MBEDTLS_MD_SHA256);
        mbedtls_x509write_crt_set_validity(&dsaCertificate, "20000101000000", "21000101000000");
        mbedtls_x509write_crt_set_subject_name(&dsaCertificate, subjectName);
        mbedtls_x509write_crt_set_subject_key(&dsaCertificate, &const_cast<mbedtls_pk_context&>(subjectKey.Context()));
        mbedtls_x509write_crt_set_issuer_name(&dsaCertificate, issuerName);
        mbedtls_x509write_crt_set_issuer_key(&dsaCertificate, &const_cast<mbedtls_pk_context&>(issuerKey.Context()));
        mbedtls_x509write_crt_set_basic_constraints(&dsaCertificate, 0, -1);
    }

    EcSecP256r1Certificate::~EcSecP256r1Certificate()
    {
        mbedtls_x509write_crt_free(&dsaCertificate);
    }

    infra::BoundedString::WithStorage<512> EcSecP256r1Certificate::Pem() const
    {
        infra::BoundedString::WithStorage<512> result(512, '\0');
        really_assert(mbedtls_x509write_crt_pem(&const_cast<mbedtls_x509write_cert&>(dsaCertificate), reinterpret_cast<unsigned char*>(const_cast<char*>(result.data())), result.size()) == 0);
        result.resize(result.find('\0') + 1);
        return result;
    }

    infra::BoundedVector<uint8_t>::WithMaxSize<512> EcSecP256r1Certificate::Der() const
    {
        infra::BoundedVector<uint8_t>::WithMaxSize<512> result(512, static_cast<uint8_t>(0));
        auto size = mbedtls_x509write_crt_der(&const_cast<mbedtls_x509write_cert&>(dsaCertificate), result.data(), result.size());
        result.erase(result.begin(), result.begin() + result.size() - size);
        return result;
    }

    EcSecP256r1PublicKey::EcSecP256r1PublicKey(const EcSecP256r1PrivateKey& privateKey, hal::SynchronousRandomDataGenerator& randomDataGenerator)
    {
        mbedtls_pk_init(&context);
        auto key = privateKey.Der();
        really_assert(mbedtls_pk_parse_key(&context, key.data(), key.size(), nullptr, 0) == 0);
    }

    EcSecP256r1PublicKey::~EcSecP256r1PublicKey()
    {
        mbedtls_pk_free(&context);
    }

    EcSecP256r1PublicKey::DerEncoded EcSecP256r1PublicKey::Der() const
    {
        DerEncoded result{};
        auto size = mbedtls_pk_write_pubkey_der(&context, result.data(), result.size());
        really_assert(size == result.size());
        return result;
    }
}
