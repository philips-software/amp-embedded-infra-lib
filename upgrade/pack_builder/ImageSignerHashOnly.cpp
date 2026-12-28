#include "upgrade/pack_builder/ImageSignerHashOnly.hpp"
#include "infra/util/ReallyAssert.hpp"
#include "mbedtls/version.h"

#if MBEDTLS_VERSION_MAJOR >= 4
#ifndef MBEDTLS_DECLARE_PRIVATE_IDENTIFIERS
#define MBEDTLS_DECLARE_PRIVATE_IDENTIFIERS
#endif
#include "mbedtls/private/sha256.h"
#else
#include "mbedtls/sha256.h"
#endif

#if MBEDTLS_VERSION_MAJOR < 3
#define mbedtls_sha256 mbedtls_sha256_ret
#endif

namespace application
{
    uint16_t ImageSignerHashOnly::SignatureMethod() const
    {
        return signatureMethod;
    }

    uint16_t ImageSignerHashOnly::SignatureLength() const
    {
        return static_cast<uint16_t>(hash.size());
    }

    std::vector<uint8_t> ImageSignerHashOnly::ImageSignature(const std::vector<uint8_t>& image)
    {
        CalculateSha256(image);

        return { hash.begin(), hash.end() };
    }

    bool ImageSignerHashOnly::CheckSignature(const std::vector<uint8_t>& signature, const std::vector<uint8_t>& image)
    {
        return signature == ImageSignature(image);
    }

    void ImageSignerHashOnly::CalculateSha256(const std::vector<uint8_t>& image)
    {
        auto result = mbedtls_sha256(image.data(), image.size(), hash.data(), 0);
        really_assert(result == 0);
    }
}
