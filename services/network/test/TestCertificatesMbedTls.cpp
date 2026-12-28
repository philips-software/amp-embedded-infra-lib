#include "hal/synchronous_interfaces/test_doubles/SynchronousRandomDataGeneratorMock.hpp"
#include "services/network/CertificatesMbedTls.hpp"
#include "services/network/test_doubles/Certificates.hpp"
#include "gmock/gmock.h"

bool operator==(const mbedtls_x509_time& lhs, const mbedtls_x509_time& rhs)
{
    return lhs.year == rhs.year &&
           lhs.mon == rhs.mon &&
           lhs.day == rhs.day &&
           lhs.hour == rhs.hour &&
           lhs.min == rhs.min &&
           lhs.sec == rhs.sec;
}

class CertificatesMbedTlsWithVerify
    : public services::CertificatesMbedTls
{
public:
    void VerifyCertificate()
    {
        uint32_t flags = 0;

        EXPECT_EQ(0, mbedtls_x509_crt_verify(&ownCertificate, &caCertificates, nullptr, "es.philips.local", &flags, nullptr, nullptr));

        if (flags != 0)
        {
            const size_t size = 2048;
            char info[size] = {};

            mbedtls_x509_crt_verify_info(info, size, "", flags);
            std::cerr << info;
        }

        EXPECT_EQ(0, flags);
    }

    void CompareDate(const mbedtls_x509_time& date)
    {
        EXPECT_EQ(date, ownCertificate.valid_to);
    }

    void VerifyWrittenCertificate(const infra::BoundedConstString& certificate)
    {
        mbedtls_x509_crt parsedCertificate;
        mbedtls_x509_crt_init(&parsedCertificate);
        ASSERT_THAT(mbedtls_x509_crt_parse(&parsedCertificate, reinterpret_cast<const unsigned char*>(certificate.data()), certificate.size()), testing::Eq(0));

        unsigned char hash[64] = {};
        auto signatureHash = parsedCertificate.MBEDTLS_PRIVATE(sig_md);
        ASSERT_THAT(mbedtls_md(mbedtls_md_info_from_type(signatureHash), parsedCertificate.tbs.p, parsedCertificate.tbs.len, hash), testing::Eq(0));
        auto& signature = parsedCertificate.MBEDTLS_PRIVATE(sig);
        EXPECT_THAT(mbedtls_pk_verify(&parsedCertificate.pk, signatureHash, hash, 0, signature.p, signature.len), testing::Eq(0));
        mbedtls_x509_crt_free(&parsedCertificate);
    }

    void VerifyKeyParameters(std::size_t bits, int expectedExponent)
    {
        EXPECT_THAT(mbedtls_pk_get_bitlen(&privateKey), testing::Eq(bits));

        psa_key_attributes_t attributes = PSA_KEY_ATTRIBUTES_INIT;
        ASSERT_THAT(mbedtls_pk_get_psa_attributes(&privateKey, PSA_KEY_USAGE_VERIFY_HASH, &attributes), testing::Eq(0));
        mbedtls_svc_key_id_t keyId = MBEDTLS_SVC_KEY_ID_INIT;
        ASSERT_THAT(mbedtls_pk_import_into_psa(&privateKey, &attributes, &keyId), testing::Eq(0));
        psa_reset_key_attributes(&attributes);

        unsigned char publicKey[PSA_EXPORT_PUBLIC_KEY_MAX_SIZE];
        std::size_t publicKeySize = 0;
        ASSERT_THAT(psa_export_public_key(keyId, publicKey, sizeof(publicKey), &publicKeySize), testing::Eq(PSA_SUCCESS));
        ASSERT_THAT(psa_destroy_key(keyId), testing::Eq(PSA_SUCCESS));

        unsigned char* position = publicKey;
        const unsigned char* end = publicKey + publicKeySize;
        std::size_t length = 0;
        ASSERT_THAT(mbedtls_asn1_get_tag(&position, end, &length, MBEDTLS_ASN1_CONSTRUCTED | MBEDTLS_ASN1_SEQUENCE), testing::Eq(0));
        ASSERT_THAT(mbedtls_asn1_get_tag(&position, end, &length, MBEDTLS_ASN1_INTEGER), testing::Eq(0));
        position += length;
        int exponent = 0;
        ASSERT_THAT(mbedtls_asn1_get_int(&position, end, &exponent), testing::Eq(0));
        EXPECT_THAT(exponent, testing::Eq(expectedExponent));
    }
};

bool CompareStringIgnoreNewline(const std::string& expected, const std::string& actual, std::string ignore = "\r\n")
{
    size_t expectedIndex = 0;
    size_t actualIndex = 0;

    while (true)
    {
        while (expectedIndex < expected.size() && ignore.find_first_of(expected[expectedIndex]) != std::string::npos)
            expectedIndex++;
        while (actualIndex < actual.size() && ignore.find_first_of(actual[actualIndex]) != std::string::npos)
            actualIndex++;

        if (expectedIndex >= expected.size())
            return actualIndex >= actual.size();
        if (actualIndex >= actual.size())
            return false;

        if (expected[expectedIndex++] != actual[actualIndex++])
            return false;
    }

    return true;
}

class CertificatesMbedTlsTest
    : public testing::Test
{
public:
    CertificatesMbedTlsTest()
    {
        certificates.AddCertificateAuthority(services::testCaCertificate);
        certificates.AddOwnCertificate(services::testServerCertificate, services::testServerKey, randomDataGenerator);
    }

    CertificatesMbedTlsWithVerify certificates;
    hal::SynchronousRandomDataGeneratorStub randomDataGenerator;
};

TEST_F(CertificatesMbedTlsTest, generate_key_preserves_non_default_public_exponent_and_size)
{
    psa_key_attributes_t attributes = PSA_KEY_ATTRIBUTES_INIT;
    psa_set_key_type(&attributes, PSA_KEY_TYPE_RSA_KEY_PAIR);
    psa_set_key_bits(&attributes, 1024);
    psa_set_key_usage_flags(&attributes, PSA_KEY_USAGE_EXPORT);
    psa_custom_key_parameters_t custom = PSA_CUSTOM_KEY_PARAMETERS_INIT;
    const unsigned char exponent[] = { 0x02, 0x01 };
    mbedtls_svc_key_id_t keyId = MBEDTLS_SVC_KEY_ID_INIT;
    ASSERT_THAT(psa_generate_key_custom(&attributes, &custom, exponent, sizeof(exponent), &keyId), testing::Eq(PSA_SUCCESS));
    psa_reset_key_attributes(&attributes);

    unsigned char contents[PSA_EXPORT_KEY_PAIR_MAX_SIZE];
    std::size_t contentsSize = 0;
    ASSERT_THAT(psa_export_key(keyId, contents, sizeof(contents), &contentsSize), testing::Eq(PSA_SUCCESS));
    ASSERT_THAT(psa_destroy_key(keyId), testing::Eq(PSA_SUCCESS));

    infra::BoundedString::WithStorage<2048> key;
    infra::StringOutputStream stream(key);
    stream << "-----BEGIN RSA PRIVATE KEY-----\r\n";
    stream << infra::AsBase64(infra::ConstByteRange(contents, contents + contentsSize));
    stream << "-----END RSA PRIVATE KEY-----\r\n";
    stream << '\0';

    CertificatesMbedTlsWithVerify generatedCertificates;
    generatedCertificates.AddOwnCertificate(services::testServerCertificate, key, randomDataGenerator);
    generatedCertificates.VerifyKeyParameters(1024, 513);
    generatedCertificates.GenerateNewKey(randomDataGenerator);
    generatedCertificates.VerifyKeyParameters(1024, 513);
}

TEST_F(CertificatesMbedTlsTest, write_private_key)
{
    infra::BoundedString::WithStorage<2048> privateKey;
    certificates.WritePrivateKey(privateKey);

    EXPECT_TRUE(CompareStringIgnoreNewline(services::testServerKey.data(), privateKey.data()));
}

TEST_F(CertificatesMbedTlsTest, load_certificate_and_key_from_byte_ranges)
{
    CertificatesMbedTlsWithVerify loadedCertificates;
    loadedCertificates.AddCertificateAuthority(services::testCaCertificate);
    auto certificate = reinterpret_cast<const unsigned char*>(services::testServerCertificate.data());
    auto key = reinterpret_cast<const unsigned char*>(services::testServerKey.data());
    loadedCertificates.AddOwnCertificate(infra::ConstByteRange(certificate, certificate + services::testServerCertificate.size()),
        infra::ConstByteRange(key, key + services::testServerKey.size()), randomDataGenerator);

    infra::BoundedString::WithStorage<2048> privateKey;
    loadedCertificates.WritePrivateKey(privateKey);
    EXPECT_TRUE(CompareStringIgnoreNewline(services::testServerKey.data(), privateKey.data()));
    loadedCertificates.VerifyCertificate();
}

TEST_F(CertificatesMbedTlsTest, generate_new_key)
{
    certificates.GenerateNewKey(randomDataGenerator);

    infra::BoundedString::WithStorage<2048> privateKey;
    certificates.WritePrivateKey(privateKey);

    EXPECT_FALSE(CompareStringIgnoreNewline(services::testServerKey.data(), privateKey.data()));
}

TEST_F(CertificatesMbedTlsTest, write_certificate)
{
    infra::BoundedString::WithStorage<2048> ownCertificate;
    certificates.WriteOwnCertificate(ownCertificate, randomDataGenerator);

    certificates.VerifyCertificate();
    certificates.VerifyWrittenCertificate(ownCertificate);
}

TEST_F(CertificatesMbedTlsTest, update_valid_to_date)
{
    certificates.UpdateValidToDate();

    infra::BoundedString::WithStorage<2048> ownCertificate;
    certificates.WriteOwnCertificate(ownCertificate, randomDataGenerator);

    certificates.CompareDate({ 9999, 12, 31, 23, 59, 59 });
}

TEST_F(CertificatesMbedTlsTest, sign_certificate_with_new_key)
{
    infra::BoundedString::WithStorage<2048> privateKey;
    certificates.GenerateNewKey(randomDataGenerator);
    certificates.WritePrivateKey(privateKey);

    infra::BoundedString::WithStorage<2048> ownCertificate;
    certificates.WriteOwnCertificate(ownCertificate, randomDataGenerator);

    certificates.VerifyCertificate();
    certificates.VerifyWrittenCertificate(ownCertificate);
}
