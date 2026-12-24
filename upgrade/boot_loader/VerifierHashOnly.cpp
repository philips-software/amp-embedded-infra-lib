#include "upgrade/boot_loader/VerifierHashOnly.hpp"
#include "infra/util/ReallyAssert.hpp"
#include "mbedtls/version.h"

#if MBEDTLS_VERSION_MAJOR >= 4
// The private SHA-256 API does not require PSA initialization or entropy.
#ifndef MBEDTLS_DECLARE_PRIVATE_IDENTIFIERS
#define MBEDTLS_DECLARE_PRIVATE_IDENTIFIERS
#endif
#include "mbedtls/private/sha256.h"
#else
#include "mbedtls/sha256.h"
#endif

namespace application
{
    bool VerifierHashOnly::IsValid(hal::SynchronousFlash& flash, const hal::SynchronousFlash::Range& signature, const hal::SynchronousFlash::Range& data) const
    {
        std::array<uint8_t, 32> messageHash = Hash(flash, data);
        std::array<uint8_t, 32> storedHash;

        if (signature.second - signature.first != storedHash.size())
            return false;

        flash.ReadBuffer(storedHash, signature.first);

        return messageHash == storedHash;
    }

    std::array<uint8_t, 32> VerifierHashOnly::Hash(hal::SynchronousFlash& flash, const hal::SynchronousFlash::Range& data) const
    {
        std::array<uint8_t, 32> hash;

        mbedtls_sha256_context ctx;
        mbedtls_sha256_init(&ctx);
        auto result = mbedtls_sha256_starts(&ctx, 0);
        really_assert_with_msg(result == 0, "mbedtls_sha256_starts failed: %d", result);

        auto message = data.first;
        while (message != data.second)
        {
            std::array<uint8_t, 256> buffer;
            auto size = std::min<std::size_t>(buffer.size(), data.second - message);
            flash.ReadBuffer(infra::ByteRange(buffer.data(), buffer.data() + size), message);
            result = mbedtls_sha256_update(&ctx, buffer.data(), size);
            really_assert_with_msg(result == 0, "mbedtls_sha256_update failed: %d", result);
            message += size;
        }

        result = mbedtls_sha256_finish(&ctx, hash.data());
        really_assert_with_msg(result == 0, "mbedtls_sha256_finish failed: %d", result);
        mbedtls_sha256_free(&ctx);

        return hash;
    }
}
