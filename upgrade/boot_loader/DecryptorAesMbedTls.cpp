#include "mbedtls/version.h"

#if MBEDTLS_VERSION_MAJOR >= 4 && !defined(MBEDTLS_DECLARE_PRIVATE_IDENTIFIERS)
// Mbed TLS 4 exposes these AES operations through its private API.
#define MBEDTLS_DECLARE_PRIVATE_IDENTIFIERS
#endif

#include "infra/util/ReallyAssert.hpp"
#include "upgrade/boot_loader/DecryptorAesMbedTls.hpp"

namespace application
{
    DecryptorAesMbedTls::DecryptorAesMbedTls(infra::ConstByteRange key)
        : currentStreamBlock()
        , counter()
    {
        really_assert(key.size() == 16 || key.size() == 24 || key.size() == 32);
        mbedtls_aes_init(&ctx);
        auto result = mbedtls_aes_setkey_enc(&ctx, key.begin(), key.size() * 8);
        really_assert_with_msg(result == 0, "mbedtls_aes_setkey_enc failed: %d", result);
    }

    infra::ByteRange DecryptorAesMbedTls::StateBuffer()
    {
        return infra::MakeByteRange(counter);
    }

    void DecryptorAesMbedTls::Reset()
    {
        currentStreamBlockOffset = 0;
    }

    void DecryptorAesMbedTls::DecryptPart(infra::ByteRange data)
    {
        auto result = mbedtls_aes_crypt_ctr(&ctx, data.size(), &currentStreamBlockOffset, counter.data(), currentStreamBlock.data(), data.begin(), data.begin());
        really_assert_with_msg(result == 0, "mbedtls_aes_crypt_ctr failed: %d", result);
    }

    bool DecryptorAesMbedTls::DecryptAndAuthenticate(infra::ByteRange data)
    {
        DecryptPart(data);

        return true;
    }
}
