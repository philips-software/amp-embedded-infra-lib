#include "services/util/Sha256MbedTls.hpp"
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

namespace services
{
    std::array<uint8_t, 32> Sha256MbedTls::Calculate(infra::ConstByteRange input) const
    {
        std::array<uint8_t, 32> output;

        auto result = mbedtls_sha256(input.begin(), input.size(), output.data(), 0);
        really_assert_with_msg(result == 0, "mbedtls_sha256 failed: %d", result);

        return output;
    }
}
