#include "mbedtls/version.h"

#if MBEDTLS_VERSION_MAJOR >= 4 && !defined(MBEDTLS_DECLARE_PRIVATE_IDENTIFIERS)
#define MBEDTLS_DECLARE_PRIVATE_IDENTIFIERS
#endif

#include "infra/util/ReallyAssert.hpp"
#include "services/util/AesMbedTls.hpp"

namespace services
{
    Aes128CtrMbedTls::Aes128CtrMbedTls()
    {
        mbedtls_aes_init(&context);
    }

    void Aes128CtrMbedTls::SetKey(const std::array<uint8_t, 16>& key)
    {
        auto result = mbedtls_aes_setkey_enc(&context, key.data(), key.size() * 8);
        really_assert_with_msg(result == 0, "mbedtls_aes_setkey_enc failed: %d", result);
    }

    void Aes128CtrMbedTls::Encrypt(std::array<uint8_t, 16>& counter, infra::ConstByteRange input, infra::ByteRange output)
    {
        size_t currentStreamBlockOffset = 0;
        std::array<uint8_t, 16> currentStreamBlock{};
        auto result = mbedtls_aes_crypt_ctr(&context, input.size(), &currentStreamBlockOffset, counter.data(), currentStreamBlock.data(), input.begin(), output.begin());
        really_assert_with_msg(result == 0, "mbedtls_aes_crypt_ctr failed: %d", result);
    }
}
