#include "services/network/CertificatesMbedTls.hpp"
#include "infra/stream/ByteOutputStream.hpp"
#include "infra/stream/StringOutputStream.hpp"
#include "infra/util/ReallyAssert.hpp"
#include "mbedtls/asn1.h"
#include "mbedtls/pk.h"
#include "mbedtls/platform_util.h"
#include <array>

namespace
{
    infra::ConstByteRange MakeConstByteRange(const mbedtls_x509_buf& buffer)
    {
        return infra::ConstByteRange(buffer.p, buffer.p + buffer.len);
    }

    bool IsRsaKey(const mbedtls_pk_context& key)
    {
        psa_key_attributes_t attributes = PSA_KEY_ATTRIBUTES_INIT;
        return mbedtls_pk_get_psa_attributes(&key, PSA_KEY_USAGE_SIGN_HASH, &attributes) == 0 && PSA_KEY_TYPE_IS_RSA(psa_get_key_type(&attributes));
    }

    mbedtls_svc_key_id_t ImportIntoPsa(const mbedtls_pk_context& key)
    {
        psa_key_attributes_t attributes = PSA_KEY_ATTRIBUTES_INIT;
        really_assert(mbedtls_pk_get_psa_attributes(&key, PSA_KEY_USAGE_SIGN_HASH, &attributes) == 0);

        mbedtls_svc_key_id_t keyId = MBEDTLS_SVC_KEY_ID_INIT;
        really_assert(mbedtls_pk_import_into_psa(&key, &attributes, &keyId) == 0);
        return keyId;
    }

    // An exported RSA public key is an RSAPublicKey: SEQUENCE { modulus INTEGER, publicExponent INTEGER }
    infra::ConstByteRange RsaPublicExponent(infra::ByteRange publicKey)
    {
        auto position = publicKey.begin();
        std::size_t length = 0;
        really_assert(mbedtls_asn1_get_tag(&position, publicKey.end(), &length, MBEDTLS_ASN1_CONSTRUCTED | MBEDTLS_ASN1_SEQUENCE) == 0);

        unsigned char* integer = nullptr;
        really_assert(mbedtls_asn1_get_integer(&position, publicKey.end(), &integer, &length) == 0);
        really_assert(mbedtls_asn1_get_integer(&position, publicKey.end(), &integer, &length) == 0);

        return infra::ConstByteRange(integer, integer + length);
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

        result = mbedtls_pk_parse_key(&privateKey, reinterpret_cast<const unsigned char*>(key.data()), key.size(), nullptr, 0);
        really_assert(result == 0);
    }

    void CertificatesMbedTls::AddOwnCertificate(infra::ConstByteRange certificate, infra::ConstByteRange key, hal::SynchronousRandomDataGenerator& randomDataGenerator)
    {
        int result = mbedtls_x509_crt_parse(&ownCertificate, certificate.begin(), certificate.size());
        really_assert(result == 0);

        result = mbedtls_pk_parse_key(&privateKey, key.begin(), key.size(), nullptr, 0);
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
        if (!IsRsaKey(privateKey))
            return;

        auto keyId = ImportIntoPsa(privateKey);
        std::array<unsigned char, PSA_EXPORT_PUBLIC_KEY_MAX_SIZE> publicKey;
        std::size_t publicKeySize = 0;
        really_assert(psa_export_public_key(keyId, publicKey.data(), publicKey.size(), &publicKeySize) == PSA_SUCCESS);
        really_assert(psa_destroy_key(keyId) == PSA_SUCCESS);

        auto exponent = RsaPublicExponent(infra::ByteRange(publicKey.data(), publicKey.data() + publicKeySize));

        psa_key_attributes_t attributes = PSA_KEY_ATTRIBUTES_INIT;
        psa_set_key_type(&attributes, PSA_KEY_TYPE_RSA_KEY_PAIR);
        psa_set_key_bits(&attributes, mbedtls_pk_get_bitlen(&privateKey));
        psa_set_key_usage_flags(&attributes, PSA_KEY_USAGE_EXPORT);

        psa_custom_key_parameters_t custom = PSA_CUSTOM_KEY_PARAMETERS_INIT;
        mbedtls_svc_key_id_t newKeyId = MBEDTLS_SVC_KEY_ID_INIT;
        really_assert(psa_generate_key_custom(&attributes, &custom, exponent.begin(), exponent.size(), &newKeyId) == PSA_SUCCESS);

        mbedtls_pk_free(&privateKey);
        mbedtls_pk_init(&privateKey);
        really_assert(mbedtls_pk_copy_from_psa(newKeyId, &privateKey) == 0);
        really_assert(psa_destroy_key(newKeyId) == PSA_SUCCESS);
    }

    void CertificatesMbedTls::WritePrivateKey(infra::BoundedString& outputBuffer)
    {
        really_assert(IsRsaKey(privateKey));
        auto keyId = ImportIntoPsa(privateKey);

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
                const auto* mdInfo = mbedtls_md_info_from_type(ownCertificate.MBEDTLS_PRIVATE(sig_md));

                if (mdInfo == nullptr || mbedtls_md(mdInfo, tbsBegin.cend(), std::distance(tbsBegin.cend(), tbsEnd.cend()), hash) != 0)
                    std::abort();

                unsigned char signature[MBEDTLS_PK_SIGNATURE_MAX_SIZE];
                size_t signatureLength = 0;

                auto result = mbedtls_pk_sign(&privateKey, ownCertificate.MBEDTLS_PRIVATE(sig_md), hash, mbedtls_md_get_size(mdInfo), signature, sizeof(signature), &signatureLength);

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
