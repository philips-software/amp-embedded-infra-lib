#include "upgrade/pack_builder/ImageAuthenticatorHmac.hpp"
#include "infra/util/ReallyAssert.hpp"
#include "mbedtls/version.h"

#if MBEDTLS_VERSION_MAJOR >= 4 && !defined(MBEDTLS_DECLARE_PRIVATE_IDENTIFIERS)
#define MBEDTLS_DECLARE_PRIVATE_IDENTIFIERS
#endif

#include "mbedtls/md.h"

namespace application
{
    ImageAuthenticatorHmac::ImageAuthenticatorHmac(infra::ConstByteRange key)
        : key(key)
    {}

    std::vector<uint8_t> ImageAuthenticatorHmac::GenerateMac(const std::vector<uint8_t>& data) const
    {
        std::vector<uint8_t> mac(32, 0);

        auto result = mbedtls_md_hmac(mbedtls_md_info_from_type(MBEDTLS_MD_SHA256), key.begin(), key.size(), data.data(), data.size(), mac.data());
        really_assert(result == 0);

        return mac;
    }
}
