#include "mbedtls/version.h"

#if MBEDTLS_VERSION_MAJOR >= 4 && !defined(MBEDTLS_DECLARE_PRIVATE_IDENTIFIERS)
#define MBEDTLS_DECLARE_PRIVATE_IDENTIFIERS
#endif

#include "infra/util/ReallyAssert.hpp"
#include "mbedtls/ecdsa.h"
#include "mbedtls/md.h"
#include "mbedtls/sha256.h"
#include "services/util/MbedTlsRandomDataGeneratorWrapper.hpp"
#include "services/util/SesameCryptoMbedTls.hpp"

#if MBEDTLS_VERSION_MAJOR >= 4
#if !defined(MBEDTLS_HMAC_DRBG_C)
#error "HmacDrbgSha256MbedTls requires MBEDTLS_HMAC_DRBG_C"
#endif
#include "mbedtls/private/hmac_drbg.h"
#else
#include "mbedtls/hmac_drbg.h"
#endif

namespace services
{
    namespace
    {
        template<std::size_t Size>
        std::array<uint8_t, Size> ConvertToBytes(const mbedtls_ecp_group& group, const mbedtls_ecp_point& x)
        {
            std::array<uint8_t, Size> result;
            std::size_t size = 0;
            int ret = mbedtls_ecp_point_write_binary(&group, &x, MBEDTLS_ECP_PF_UNCOMPRESSED, &size, result.data(), result.size());
            really_assert_with_msg(ret == 0, "mbedtls_ecp_point_write_binary failed: %d", ret);
            really_assert(size == result.size());
            return result;
        }

        template<std::size_t Size>
        std::array<uint8_t, Size> ConvertToBytes(mbedtls_mpi& x)
        {
            std::array<uint8_t, Size> result;
            int ret = mbedtls_mpi_write_binary(&x, result.data(), result.size());
            really_assert_with_msg(ret == 0, "mbedtls_mpi_write_binary failed: %d", ret);
            return result;
        }

        bool IsAllowedCertificateDigest(mbedtls_md_type_t digest)
        {
            return digest == MBEDTLS_MD_SHA256 || digest == MBEDTLS_MD_SHA384 || digest == MBEDTLS_MD_SHA512;
        }
    }

    EcSecP256r1DiffieHellmanMbedTls::EcSecP256r1DiffieHellmanMbedTls(hal::SynchronousRandomDataGenerator& randomDataGenerator)
        : randomDataGenerator(randomDataGenerator)
    {
        mbedtls_ecp_group_init(&group);
        int ret = mbedtls_ecp_group_load(&group, MBEDTLS_ECP_DP_SECP256R1);
        really_assert_with_msg(ret == 0, "mbedtls_ecp_group_load failed: %d", ret);

        mbedtls_mpi_init(&privateKey);
        mbedtls_ecp_point_init(&publicKey);

        ret = mbedtls_ecdh_gen_public(&group, &privateKey, &publicKey, &MbedTlsRandomDataGeneratorWrapper, &randomDataGenerator);
        really_assert_with_msg(ret == 0, "mbedtls_ecdh_gen_public failed: %d", ret);
    }

    EcSecP256r1DiffieHellmanMbedTls::~EcSecP256r1DiffieHellmanMbedTls()
    {
        mbedtls_ecp_point_free(&publicKey);
        mbedtls_mpi_free(&privateKey);
    }

    std::array<uint8_t, 65> EcSecP256r1DiffieHellmanMbedTls::PublicKey() const
    {
        return ConvertToBytes<65>(group, publicKey);
    }

    std::array<uint8_t, 32> EcSecP256r1DiffieHellmanMbedTls::SharedSecret(infra::ConstByteRange otherPublicKey) const
    {
        mbedtls_mpi z;
        mbedtls_mpi_init(&z);

        mbedtls_ecp_point dhOtherPublicKey;
        mbedtls_ecp_point_init(&dhOtherPublicKey);
        int ret = mbedtls_ecp_point_read_binary(&group, &dhOtherPublicKey, otherPublicKey.begin(), otherPublicKey.size());
        really_assert_with_msg(ret == 0, "mbedtls_ecp_point_read_binary failed: %d", ret);

        ret = mbedtls_ecdh_compute_shared(const_cast<mbedtls_ecp_group*>(&group), &z, &dhOtherPublicKey, &privateKey, &MbedTlsRandomDataGeneratorWrapper, &randomDataGenerator);
        really_assert_with_msg(ret == 0, "mbedtls_ecdh_compute_shared failed: %d", ret);

        auto sharedSecret = ConvertToBytes<32>(z);

        mbedtls_ecp_point_free(&dhOtherPublicKey);
        mbedtls_mpi_free(&z);

        return sharedSecret;
    }

    EcSecP256r1DsaSignerMbedTls::EcSecP256r1DsaSignerMbedTls(infra::ConstByteRange dsaCertificatePrivateKey, hal::SynchronousRandomDataGenerator& randomDataGenerator)
        : randomDataGenerator(randomDataGenerator)
    {
        mbedtls_ecp_group_init(&group);
        int ret = mbedtls_ecp_group_load(&group, MBEDTLS_ECP_DP_SECP256R1);
        really_assert_with_msg(ret == 0, "mbedtls_ecp_group_load failed: %d", ret);

        mbedtls_ecdh_init(&context);
        ret = mbedtls_ecdh_setup(&context, group.id);
        really_assert_with_msg(ret == 0, "mbedtls_ecdh_setup failed: %d", ret);

        mbedtls_mpi_init(&privateKey);
        mbedtls_ecp_point dsaPublicKey;
        mbedtls_ecp_point_init(&dsaPublicKey);

        mbedtls_pk_context dsaPrivateKeyContext;
        mbedtls_pk_init(&dsaPrivateKeyContext);
        ret = mbedtls_pk_parse_key(&dsaPrivateKeyContext, dsaCertificatePrivateKey.begin(), dsaCertificatePrivateKey.size(), nullptr, 0, &MbedTlsRandomDataGeneratorWrapper, &randomDataGenerator);
        really_assert_with_msg(ret == 0, "mbedtls_pk_parse_key failed: %d", ret);
        ret = mbedtls_ecp_export(mbedtls_pk_ec(dsaPrivateKeyContext), &group, &privateKey, &dsaPublicKey);
        really_assert_with_msg(ret == 0, "mbedtls_ecp_export failed: %d", ret);
        mbedtls_pk_free(&dsaPrivateKeyContext);
        mbedtls_ecp_point_free(&dsaPublicKey);
    }

    EcSecP256r1DsaSignerMbedTls::~EcSecP256r1DsaSignerMbedTls()
    {
        mbedtls_mpi_free(&privateKey);
        mbedtls_ecdh_free(&context);
        mbedtls_ecp_group_free(&group);
    }

    std::pair<std::array<uint8_t, 32>, std::array<uint8_t, 32>> EcSecP256r1DsaSignerMbedTls::Sign(infra::ConstByteRange data) const
    {
        std::array<uint8_t, 32> hash;

        auto result = mbedtls_sha256(data.begin(), data.size(), hash.data(), 0);
        assert(result == 0);

        mbedtls_mpi r;
        mbedtls_mpi_init(&r);
        mbedtls_mpi s;
        mbedtls_mpi_init(&s);

        int ret = mbedtls_ecdsa_sign(const_cast<mbedtls_ecp_group*>(&group), &r, &s, &privateKey, hash.data(), hash.size(), &MbedTlsRandomDataGeneratorWrapper, &randomDataGenerator);
        really_assert_with_msg(ret == 0, "mbedtls_ecdsa_sign failed: %d", ret);

        auto encodedR = ConvertToBytes<32>(r);
        auto encodedS = ConvertToBytes<32>(s);

        mbedtls_mpi_free(&s);
        mbedtls_mpi_free(&r);

        return { encodedR, encodedS };
    }

    EcSecP256r1DsaVerifierMbedTls::EcSecP256r1DsaVerifierMbedTls(infra::ConstByteRange dsaPublicKey)
        : valid(true) // No verification of root certificate is performed when directly given a public key
    {
        mbedtls_ecp_group_init(&group);
        int ret = mbedtls_ecp_group_load(&group, MBEDTLS_ECP_DP_SECP256R1);
        really_assert_with_msg(ret == 0, "mbedtls_ecp_group_load failed: %d", ret);

        mbedtls_ecp_point_init(&publicKey);

        mbedtls_ecp_group unusedGroup;
        mbedtls_mpi unusedDsaPrivateKey;
        mbedtls_ecp_group_init(&unusedGroup);
        mbedtls_mpi_init(&unusedDsaPrivateKey);

        mbedtls_pk_context publicKeyContext;
        mbedtls_pk_init(&publicKeyContext);
        ret = mbedtls_pk_parse_public_key(&publicKeyContext, dsaPublicKey.begin(), dsaPublicKey.size());
        really_assert_with_msg(ret == 0, "mbedtls_pk_parse_public_key failed: %d", ret);
        ret = mbedtls_ecp_export(mbedtls_pk_ec(publicKeyContext), &unusedGroup, &unusedDsaPrivateKey, &publicKey);
        really_assert_with_msg(ret == 0, "mbedtls_ecp_export failed: %d", ret);
        mbedtls_pk_free(&publicKeyContext);

        mbedtls_mpi_free(&unusedDsaPrivateKey);
        mbedtls_ecp_group_free(&unusedGroup);
    }

    EcSecP256r1DsaVerifierMbedTls::EcSecP256r1DsaVerifierMbedTls(infra::ConstByteRange dsaCertificate, infra::ConstByteRange rootCaCertificate)
    {
        mbedtls_x509_crt rootCertificate;
        mbedtls_x509_crt_init(&rootCertificate);
        int ret = mbedtls_x509_crt_parse(&rootCertificate, rootCaCertificate.begin(), rootCaCertificate.size());
        really_assert_with_msg(ret == 0, "mbedtls_x509_crt_parse failed: %d", ret);
        const auto rootKeyType = mbedtls_pk_get_type(&rootCertificate.pk);
        really_assert_with_msg(rootKeyType == MBEDTLS_PK_ECKEY, "Root CA key is not an EC key: %d", static_cast<int>(rootKeyType));

        mbedtls_ecp_group_init(&group);
        ret = mbedtls_ecp_group_load(&group, MBEDTLS_ECP_DP_SECP256R1);
        really_assert_with_msg(ret == 0, "mbedtls_ecp_group_load failed: %d", ret);

        mbedtls_ecp_point_init(&publicKey);

        mbedtls_ecp_group unusedGroup;
        mbedtls_mpi unusedDsaPrivateKey;
        mbedtls_ecp_group_init(&unusedGroup);
        mbedtls_mpi_init(&unusedDsaPrivateKey);

        mbedtls_x509_crt certificate;
        mbedtls_x509_crt_init(&certificate);

        ret = mbedtls_x509_crt_parse(&certificate, dsaCertificate.begin(), dsaCertificate.size());
        really_assert_with_msg(ret == 0, "mbedtls_x509_crt_parse failed: %d", ret);
        const auto certificateKeyType = mbedtls_pk_get_type(&certificate.pk);
        really_assert_with_msg(certificateKeyType == MBEDTLS_PK_ECKEY, "DSA certificate key is not an EC key: %d", static_cast<int>(certificateKeyType));

        std::array<uint8_t, MBEDTLS_MD_MAX_SIZE> hash;
        auto signatureMd = certificate.MBEDTLS_PRIVATE(sig_md);
        const mbedtls_md_info_t* mdInfo = mbedtls_md_info_from_type(signatureMd);
        valid = IsAllowedCertificateDigest(signatureMd) &&
                mdInfo != nullptr &&
                mbedtls_md(mdInfo, certificate.tbs.p, certificate.tbs.len, hash.data()) == 0 &&
                mbedtls_pk_verify(&rootCertificate.pk, signatureMd, hash.data(), mbedtls_md_get_size(mdInfo), certificate.MBEDTLS_PRIVATE(sig).p, certificate.MBEDTLS_PRIVATE(sig).len) == 0;

        ret = mbedtls_ecp_export(mbedtls_pk_ec(certificate.pk), &unusedGroup, &unusedDsaPrivateKey, &publicKey);
        really_assert_with_msg(ret == 0, "mbedtls_ecp_export failed: %d", ret);

        mbedtls_x509_crt_free(&certificate);

        mbedtls_mpi_free(&unusedDsaPrivateKey);
        mbedtls_ecp_group_free(&unusedGroup);
        mbedtls_x509_crt_free(&rootCertificate);
    }

    EcSecP256r1DsaVerifierMbedTls::~EcSecP256r1DsaVerifierMbedTls()
    {
        mbedtls_ecp_point_free(&publicKey);
        mbedtls_ecp_group_free(&group);
    }

    bool EcSecP256r1DsaVerifierMbedTls::Verify(infra::ConstByteRange data, infra::ConstByteRange signatureR, infra::ConstByteRange signatureS) const
    {
        if (!valid)
            return false;

        std::array<uint8_t, 32> hash;

        auto hashResult = mbedtls_sha256(data.begin(), data.size(), hash.data(), 0);
        assert(hashResult == 0);

        mbedtls_mpi r;
        mbedtls_mpi_init(&r);
        mbedtls_mpi s;
        mbedtls_mpi_init(&s);

        int ret = mbedtls_mpi_read_binary(&r, signatureR.begin(), signatureR.size());
        really_assert_with_msg(ret == 0, "mbedtls_mpi_read_binary failed: %d", ret);
        ret = mbedtls_mpi_read_binary(&s, signatureS.begin(), signatureS.size());
        really_assert_with_msg(ret == 0, "mbedtls_mpi_read_binary failed: %d", ret);

        bool result = mbedtls_ecdsa_verify(const_cast<mbedtls_ecp_group*>(&group), hash.data(), hash.size(), &publicKey, &r, &s) == 0;

        mbedtls_mpi_free(&s);
        mbedtls_mpi_free(&r);

        return result;
    }

    void HmacDrbgSha256MbedTls::Expand(infra::ConstByteRange seed, infra::ByteRange expandedMaterial) const
    {
        mbedtls_hmac_drbg_context context;
        mbedtls_hmac_drbg_init(&context);

        int ret = mbedtls_hmac_drbg_seed_buf(&context, mbedtls_md_info_from_type(MBEDTLS_MD_SHA256), seed.begin(), seed.size());
        really_assert_with_msg(ret == 0, "mbedtls_hmac_drbg_seed_buf failed: %d", ret);
        ret = mbedtls_hmac_drbg_random(&context, expandedMaterial.begin(), expandedMaterial.size());
        really_assert_with_msg(ret == 0, "mbedtls_hmac_drbg_random failed: %d", ret);

        mbedtls_hmac_drbg_free(&context);
    }

    AesGcmEncryptionMbedTls::AesGcmEncryptionMbedTls()
    {
        mbedtls_gcm_init(&context);
    }

    AesGcmEncryptionMbedTls::~AesGcmEncryptionMbedTls()
    {
        mbedtls_gcm_free(&context);
    }

    void AesGcmEncryptionMbedTls::EncryptWithKey(infra::ConstByteRange key)
    {
        auto result = mbedtls_gcm_setkey(&context, MBEDTLS_CIPHER_ID_AES, key.begin(), key.size() * 8);
        really_assert(result == 0);
    }

    void AesGcmEncryptionMbedTls::DecryptWithKey(infra::ConstByteRange key)
    {
        auto result = mbedtls_gcm_setkey(&context, MBEDTLS_CIPHER_ID_AES, key.begin(), key.size() * 8);
        really_assert(result == 0);
    }

    void AesGcmEncryptionMbedTls::Encrypt(infra::ConstByteRange iv, infra::ByteRange data)
    {
        really_assert(data.size() >= blockSize);
        const auto payloadSize = data.size() - blockSize;
        int ret = mbedtls_gcm_crypt_and_tag(&context, MBEDTLS_GCM_ENCRYPT, payloadSize, iv.begin(), iv.size(), nullptr, 0, data.begin(), data.begin(), blockSize, data.begin() + payloadSize);
        really_assert_with_msg(ret == 0, "mbedtls_gcm_crypt_and_tag failed: %d", ret);
    }

    bool AesGcmEncryptionMbedTls::Decrypt(infra::ConstByteRange iv, infra::ByteRange data)
    {
        really_assert(data.size() >= blockSize);
        const auto payloadSize = data.size() - blockSize;
        auto result = mbedtls_gcm_auth_decrypt(&context, payloadSize, iv.begin(), iv.size(), nullptr, 0, data.begin() + payloadSize, blockSize, data.begin(), data.begin());
        really_assert(result == 0 || result == MBEDTLS_ERR_GCM_AUTH_FAILED);
        return result == 0;
    }

    SesameSecuredMbedTlsEncryptors::SesameSecuredMbedTlsEncryptors()
        : AesGcmEncryptors{ detail::MbedTlsEncryptors::sendEncryption, detail::MbedTlsEncryptors::receiveEncryption }
    {}

    EcSecP256r1PrivateKey::EcSecP256r1PrivateKey(hal::SynchronousRandomDataGenerator& randomDataGenerator)
    {
        mbedtls_pk_init(&context);
        int ret = mbedtls_pk_setup(&context, mbedtls_pk_info_from_type(MBEDTLS_PK_ECKEY));
        really_assert_with_msg(ret == 0, "mbedtls_pk_setup failed: %d", ret);
        ret = mbedtls_ecp_gen_key(MBEDTLS_ECP_DP_SECP256R1, mbedtls_pk_ec(context), &services::MbedTlsRandomDataGeneratorWrapper, &randomDataGenerator);
        really_assert_with_msg(ret == 0, "mbedtls_ecp_gen_key failed: %d", ret);
    }

    EcSecP256r1PrivateKey::EcSecP256r1PrivateKey(infra::ConstByteRange key, hal::SynchronousRandomDataGenerator& randomDataGenerator)
    {
        mbedtls_pk_init(&context);
        int ret = mbedtls_pk_setup(&context, mbedtls_pk_info_from_type(MBEDTLS_PK_ECKEY));
        really_assert_with_msg(ret == 0, "mbedtls_pk_setup failed: %d", ret);
        ret = mbedtls_pk_parse_key(&context, key.begin(), key.size(), nullptr, 0, &services::MbedTlsRandomDataGeneratorWrapper, &randomDataGenerator);
        really_assert_with_msg(ret == 0, "mbedtls_pk_parse_key failed: %d", ret);
    }

    EcSecP256r1PrivateKey::~EcSecP256r1PrivateKey()
    {
        mbedtls_pk_free(&context);
    }

    infra::BoundedString::WithStorage<228> EcSecP256r1PrivateKey::Pem() const
    {
        infra::BoundedString::WithStorage<228> result(228, '\0');
        int ret = mbedtls_pk_write_key_pem(&context, reinterpret_cast<unsigned char*>(result.data()), result.size());
        really_assert_with_msg(ret == 0, "mbedtls_pk_write_key_pem failed: %d", ret);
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
        : randomDataGenerator(randomDataGenerator)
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
        int ret = mbedtls_x509write_crt_pem(&const_cast<mbedtls_x509write_cert&>(dsaCertificate), reinterpret_cast<unsigned char*>(const_cast<char*>(result.data())), result.size(), &services::MbedTlsRandomDataGeneratorWrapper, &randomDataGenerator);
        really_assert_with_msg(ret == 0, "mbedtls_x509write_crt_pem failed: %d", ret);
        result.resize(result.find('\0') + 1);
        return result;
    }

    infra::BoundedVector<uint8_t>::WithMaxSize<512> EcSecP256r1Certificate::Der() const
    {
        infra::BoundedVector<uint8_t>::WithMaxSize<512> result(512, static_cast<uint8_t>(0));
        auto size = mbedtls_x509write_crt_der(&const_cast<mbedtls_x509write_cert&>(dsaCertificate), result.data(), result.size(), &services::MbedTlsRandomDataGeneratorWrapper, &randomDataGenerator);
        result.erase(result.begin(), result.begin() + result.size() - size);
        return result;
    }

    EcSecP256r1PublicKey::EcSecP256r1PublicKey(const EcSecP256r1PrivateKey& privateKey, hal::SynchronousRandomDataGenerator& randomDataGenerator)
    {
        mbedtls_pk_init(&context);
        int ret = mbedtls_pk_setup(&context, mbedtls_pk_info_from_type(MBEDTLS_PK_ECKEY));
        really_assert_with_msg(ret == 0, "mbedtls_pk_setup failed: %d", ret);
        auto key = privateKey.Der();
        ret = mbedtls_pk_parse_key(&context, key.data(), key.size(), nullptr, 0, &services::MbedTlsRandomDataGeneratorWrapper, &randomDataGenerator);
        really_assert_with_msg(ret == 0, "mbedtls_pk_parse_key failed: %d", ret);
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
