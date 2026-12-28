#include "services/network/CertificatesMbedTls.hpp"
#include "infra/stream/ByteOutputStream.hpp"
#include "infra/stream/StringOutputStream.hpp"
#include "infra/util/ReallyAssert.hpp"
#include "mbedtls/pk.h"
#include "mbedtls/platform_util.h"
#include "mbedtls/version.h"
#include "services/util/MbedTlsRandomDataGeneratorWrapper.hpp"

#if MBEDTLS_VERSION_MAJOR < 4
#include "mbedtls/rsa.h"
#endif

#if MBEDTLS_VERSION_MAJOR < 3
#define MBEDTLS_PRIVATE(member) member
#endif

namespace
{
#if MBEDTLS_VERSION_MAJOR >= 4
    int ExtractExponent(const mbedtls_pk_context& key)
    {
        psa_key_attributes_t attributes = PSA_KEY_ATTRIBUTES_INIT;
        really_assert(mbedtls_pk_get_psa_attributes(&key, PSA_KEY_USAGE_VERIFY_HASH, &attributes) == 0);

        mbedtls_svc_key_id_t keyId = MBEDTLS_SVC_KEY_ID_INIT;
        really_assert(mbedtls_pk_import_into_psa(&key, &attributes, &keyId) == 0);
        psa_reset_key_attributes(&attributes);

        unsigned char publicKey[PSA_EXPORT_PUBLIC_KEY_MAX_SIZE];
        std::size_t publicKeySize = 0;
        really_assert(psa_export_public_key(keyId, publicKey, sizeof(publicKey), &publicKeySize) == PSA_SUCCESS);
        really_assert(psa_destroy_key(keyId) == PSA_SUCCESS);

        unsigned char* position = publicKey;
        const unsigned char* end = publicKey + publicKeySize;
        std::size_t length = 0;
        really_assert(mbedtls_asn1_get_tag(&position, end, &length, MBEDTLS_ASN1_CONSTRUCTED | MBEDTLS_ASN1_SEQUENCE) == 0);
        really_assert(length == static_cast<std::size_t>(end - position));
        really_assert(mbedtls_asn1_get_tag(&position, end, &length, MBEDTLS_ASN1_INTEGER) == 0);
        position += length;

        int exponent = 0;
        really_assert(mbedtls_asn1_get_int(&position, end, &exponent) == 0);
        really_assert(position == end);
        return exponent;
    }
#else
    int32_t ExtractExponent(const mbedtls_rsa_context& rsaContext)
    {
        uint32_t exponent = 0;
        mbedtls_mpi_write_binary(&rsaContext.MBEDTLS_PRIVATE(E), reinterpret_cast<unsigned char*>(&exponent), sizeof(uint32_t));
        exponent = (exponent << 16) | (exponent >> 16);
        exponent = ((exponent & 0x00ff00ff) << 8) | ((exponent & 0xff00ff00) >> 8);

        return exponent;
    }
#endif

    infra::ConstByteRange MakeConstByteRange(const mbedtls_x509_buf& buffer)
    {
        return infra::ConstByteRange(buffer.p, buffer.p + buffer.len);
    }
}

namespace services
{
    CertificatesMbedTls::CertificatesMbedTls()
    {
        mbedtls_x509_crt_init(&caCertificates);
        mbedtls_x509_crt_init(&ownCertificate);
        mbedtls_pk_init(&privateKey);

        really_assert(psa_crypto_init() == PSA_SUCCESS);
    }

    CertificatesMbedTls::~CertificatesMbedTls()
    {
        mbedtls_pk_free(&privateKey);
        mbedtls_x509_crt_free(&caCertificates);
        mbedtls_x509_crt_free(&ownCertificate);
    }

    void CertificatesMbedTls::AddCertificateAuthority(infra::ConstByteRange certificate)
    {
        int result = mbedtls_x509_crt_parse(&caCertificates, certificate.begin(), certificate.size());
        really_assert(result == 0);
    }

    void CertificatesMbedTls::AddCertificateAuthority(const infra::BoundedConstString& certificate)
    {
        int result = mbedtls_x509_crt_parse(&caCertificates, reinterpret_cast<const unsigned char*>(certificate.data()), certificate.size());
        really_assert(result == 0);
    }

    void CertificatesMbedTls::AddOwnCertificate(const infra::BoundedConstString& certificate, const infra::BoundedConstString& key, hal::SynchronousRandomDataGenerator& randomDataGenerator)
    {
        int result = mbedtls_x509_crt_parse(&ownCertificate, reinterpret_cast<const unsigned char*>(certificate.data()), certificate.size());
        really_assert(result == 0);

#if MBEDTLS_VERSION_MAJOR < 3 || MBEDTLS_VERSION_MAJOR >= 4
        static_cast<void>(randomDataGenerator);
        result = mbedtls_pk_parse_key(&privateKey, reinterpret_cast<const unsigned char*>(key.data()), key.size(), nullptr, 0);
#else
        result = mbedtls_pk_parse_key(&privateKey, reinterpret_cast<const unsigned char*>(key.data()), key.size(), nullptr, 0, &MbedTlsRandomDataGeneratorWrapper, &randomDataGenerator);
#endif
        really_assert(result == 0);
    }

    void CertificatesMbedTls::AddOwnCertificate(infra::ConstByteRange certificate, infra::ConstByteRange key, hal::SynchronousRandomDataGenerator& randomDataGenerator)
    {
        int result = mbedtls_x509_crt_parse(&ownCertificate, certificate.begin(), certificate.size());
        really_assert(result == 0);

#if MBEDTLS_VERSION_MAJOR < 3 || MBEDTLS_VERSION_MAJOR >= 4
        static_cast<void>(randomDataGenerator);
        result = mbedtls_pk_parse_key(&privateKey, reinterpret_cast<const unsigned char*>(key.begin()), key.size(), nullptr, 0);
#else
        result = mbedtls_pk_parse_key(&privateKey, key.begin(), key.size(), nullptr, 0, &MbedTlsRandomDataGeneratorWrapper, &randomDataGenerator);
#endif
        really_assert(result == 0);
    }

    void CertificatesMbedTls::Config(mbedtls_ssl_config& sslConfig)
    {
        mbedtls_ssl_conf_ca_chain(&sslConfig, &caCertificates, nullptr);
        int result = mbedtls_ssl_conf_own_cert(&sslConfig, &ownCertificate, &privateKey);
        really_assert(result == 0);
    }

    void CertificatesMbedTls::GenerateNewKey(hal::SynchronousRandomDataGenerator& randomDataGenerator)
    {
#if MBEDTLS_VERSION_MAJOR >= 4
        static_cast<void>(randomDataGenerator);
        if (mbedtls_pk_get_key_type(&privateKey) != PSA_KEY_TYPE_RSA_KEY_PAIR)
            return;

        auto keySizeInBits = mbedtls_pk_get_bitlen(&privateKey);
        auto exponent = ExtractExponent(privateKey);

        psa_key_attributes_t attributes = PSA_KEY_ATTRIBUTES_INIT;
        psa_set_key_type(&attributes, PSA_KEY_TYPE_RSA_KEY_PAIR);
        psa_set_key_bits(&attributes, keySizeInBits);
        psa_set_key_usage_flags(&attributes, PSA_KEY_USAGE_EXPORT);

        mbedtls_svc_key_id_t keyId = MBEDTLS_SVC_KEY_ID_INIT;
        if (exponent == 65537)
            really_assert(psa_generate_key(&attributes, &keyId) == PSA_SUCCESS);
        else
        {
            // TF-PSA-Crypto 1.3's built-in RSA driver expects big-endian despite its API documentation.
            unsigned char exponentBytes[] = {
                static_cast<unsigned char>(exponent >> 24),
                static_cast<unsigned char>(exponent >> 16),
                static_cast<unsigned char>(exponent >> 8),
                static_cast<unsigned char>(exponent)
            };
            psa_custom_key_parameters_t custom = PSA_CUSTOM_KEY_PARAMETERS_INIT;
            really_assert(psa_generate_key_custom(&attributes, &custom, exponentBytes, sizeof(exponentBytes), &keyId) == PSA_SUCCESS);
        }
        psa_reset_key_attributes(&attributes);

        mbedtls_pk_free(&privateKey);
        mbedtls_pk_init(&privateKey);
        really_assert(mbedtls_pk_copy_from_psa(keyId, &privateKey) == 0);
        really_assert(psa_destroy_key(keyId) == PSA_SUCCESS);
        really_assert(ExtractExponent(privateKey) == exponent);
#else
        if (mbedtls_pk_get_type(&privateKey) != MBEDTLS_PK_RSA)
            return;

        mbedtls_rsa_context* rsaContext = mbedtls_pk_rsa(privateKey);
        really_assert(rsaContext != nullptr);

        size_t keySizeInBits = mbedtls_pk_get_bitlen(&privateKey);
        int32_t exponent = ExtractExponent(*rsaContext);

        int result = mbedtls_rsa_gen_key(rsaContext, &MbedTlsRandomDataGeneratorWrapper, &randomDataGenerator, keySizeInBits, exponent);
        really_assert(result == 0);
#endif
    }

    void CertificatesMbedTls::WritePrivateKey(infra::BoundedString& outputBuffer)
    {
        psa_key_attributes_t attributes = PSA_KEY_ATTRIBUTES_INIT;
        really_assert(mbedtls_pk_get_psa_attributes(&privateKey, PSA_KEY_USAGE_SIGN_HASH, &attributes) == 0);
        really_assert(psa_get_key_type(&attributes) == PSA_KEY_TYPE_RSA_KEY_PAIR);

        mbedtls_svc_key_id_t keyId = MBEDTLS_SVC_KEY_ID_INIT;
        really_assert(mbedtls_pk_import_into_psa(&privateKey, &attributes, &keyId) == 0);

        unsigned char contents[PSA_EXPORT_KEY_PAIR_MAX_SIZE];
        std::size_t contentsSize = 0;
        really_assert(psa_export_key(keyId, contents, sizeof(contents), &contentsSize) == PSA_SUCCESS);
        really_assert(psa_destroy_key(keyId) == PSA_SUCCESS);

        outputBuffer.clear();
        infra::StringOutputStream stream(outputBuffer);
        stream << "-----BEGIN RSA PRIVATE KEY-----\r\n";
        stream << infra::AsBase64(infra::ConstByteRange(contents, contents + contentsSize));
        stream << "-----END RSA PRIVATE KEY-----\r\n";
        stream << '\0';

        mbedtls_platform_zeroize(contents, sizeof(contents));
    }

    void CertificatesMbedTls::WriteOwnCertificate(infra::BoundedString& outputBuffer, hal::SynchronousRandomDataGenerator& randomDataGenerator)
    {
        infra::ByteOutputStream::WithStorage<2048> contentsStream;

        infra::Asn1Formatter formatter(contentsStream);
        {
            infra::ByteRange tbsBegin;
            infra::ByteRange tbsEnd;

            auto certificateSequence = formatter.StartSequence();
            {
                tbsBegin = contentsStream.Writer().Processed();
                {
                    auto tbsSequence = certificateSequence.StartSequence();

                    // Version
                    {
                        auto versionContext = tbsSequence.StartContextSpecific();
                        versionContext.Add(uint8_t(ownCertificate.version - 1));
                    }

                    // Serial
                    tbsSequence.AddSerial(MakeConstByteRange(ownCertificate.serial));

                    // Signature Object ID
                    X509AddAlgorithm(tbsSequence, ownCertificate.sig_oid);

                    // Issuer Name
                    {
                        auto issuerSequence = tbsSequence.StartSequence();
                        X509AddName(issuerSequence, ownCertificate.issuer);
                    }

                    // Validity
                    {
                        auto timeSequence = tbsSequence.StartSequence();
                        X509AddTime(timeSequence, ownCertificate.valid_from);
                        X509AddTime(timeSequence, ownCertificate.valid_to);
                    }

                    // Subject Name
                    {
                        auto subjectSequence = tbsSequence.StartSequence();
                        X509AddName(subjectSequence, ownCertificate.subject);
                    }

                    // PublicKeyInfo
                    {
                        // AlgorithmIdentifier (SEQUENCE 2 + OID 11 + NULL 2 = 15) + BIT STRING header 4 + unused-bits byte 1 + outer SEQUENCE header 4.
                        constexpr std::size_t subjectPublicKeyInfoOverhead = 24;
                        unsigned char spki[PSA_EXPORT_PUBLIC_KEY_MAX_SIZE + subjectPublicKeyInfoOverhead];

                        auto length = mbedtls_pk_write_pubkey_der(&privateKey, spki, sizeof(spki));
                        really_assert(length > 0);

                        tbsSequence.AddConstructed(infra::ConstByteRange(spki + sizeof(spki) - length, spki + sizeof(spki)));
                    }

                    //  v3 Extensions
                    if (ownCertificate.version == 3)
                        tbsSequence.AddContextSpecific(3, MakeConstByteRange(ownCertificate.v3_ext));
                }

                tbsEnd = contentsStream.Writer().Processed();

                // Sign new certificate
                unsigned char hash[64] = {};

                if (mbedtls_md(mbedtls_md_info_from_type(ownCertificate.MBEDTLS_PRIVATE(sig_md)), tbsBegin.cend(), std::distance(tbsBegin.cend(), tbsEnd.cend()), hash) != 0)
                    std::abort();

                unsigned char signature[MBEDTLS_MPI_MAX_SIZE];
                size_t signatureLength = 0;

#if MBEDTLS_VERSION_MAJOR < 3
                auto result = mbedtls_pk_sign(&privateKey, ownCertificate.sig_md, hash, 0, signature, &signatureLength, &MbedTlsRandomDataGeneratorWrapper, &randomDataGenerator);
#elif MBEDTLS_VERSION_MAJOR >= 4
                static_cast<void>(randomDataGenerator);
                auto result = mbedtls_pk_sign(&privateKey, ownCertificate.MBEDTLS_PRIVATE(sig_md), hash, 0, signature, sizeof(signature), &signatureLength);
#else
                auto result = mbedtls_pk_sign(&privateKey, ownCertificate.MBEDTLS_PRIVATE(sig_md), hash, 0, signature, sizeof(signature), &signatureLength, &MbedTlsRandomDataGeneratorWrapper, &randomDataGenerator);
#endif

                if (result != 0)
                    std::abort();

                X509AddAlgorithm(certificateSequence, ownCertificate.sig_oid);
                certificateSequence.AddBitString(infra::ConstByteRange(signature, signature + signatureLength));
            }
        }

        outputBuffer.clear();
        infra::StringOutputStream stream(outputBuffer);
        stream << "-----BEGIN CERTIFICATE-----\r\n";
        stream << infra::AsBase64(contentsStream.Writer().Processed());
        stream << "-----END CERTIFICATE-----\r\n";
        stream << '\0';
    }

    void CertificatesMbedTls::UpdateValidToDate()
    {
        ownCertificate.valid_to = unlimitedExpirationDate;
    }

    void CertificatesMbedTls::X509AddAlgorithm(infra::Asn1Formatter& root, const mbedtls_x509_buf& oid) const
    {
        auto algorithmSequence = root.StartSequence();
        algorithmSequence.AddObjectId(MakeConstByteRange(oid));
        algorithmSequence.AddOptional<uint8_t>(std::nullopt);
    }

    void CertificatesMbedTls::X509AddName(infra::Asn1Formatter& root, const mbedtls_x509_name& name) const
    {
        const mbedtls_x509_name* node = &name;

        while (node)
        {
            auto name = root.StartSet();
            {
                auto attributeTypeAndValueSequence = name.StartSequence();
                attributeTypeAndValueSequence.AddObjectId(MakeConstByteRange(node->oid));
                attributeTypeAndValueSequence.AddPrintableString(MakeConstByteRange(node->val));
            }

            node = node->next;
        }
    }

    void CertificatesMbedTls::X509AddTime(infra::Asn1Formatter& root, const mbedtls_x509_time& time) const
    {
        root.AddTime(time.year, time.mon, time.day, time.hour, time.min, time.sec);
    }
}
