#include "upgrade/pack_builder/ImageEncryptorAes.hpp"
#include "infra/util/ReallyAssert.hpp"
#include "mbedtls/version.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <stdexcept>

#if MBEDTLS_VERSION_MAJOR >= 4
#ifndef MBEDTLS_DECLARE_PRIVATE_IDENTIFIERS
#define MBEDTLS_DECLARE_PRIVATE_IDENTIFIERS
#endif
#include "mbedtls/private/aes.h"
#else
#include "mbedtls/aes.h"
#endif

extern "C"
{
#include "crypto/tiny-aes128/TinyAes.h"
}

namespace application
{
    ImageEncryptorAes::ImageEncryptorAes(hal::SynchronousRandomDataGenerator& randomDataGenerator, infra::ConstByteRange key)
        : randomDataGenerator(randomDataGenerator)
        , key(key)
    {}

    uint32_t ImageEncryptorAes::EncryptionAndMacMethod() const
    {
        return encryptionAndMacMethod;
    }

    std::vector<uint8_t> ImageEncryptorAes::Secure(const std::vector<uint8_t>& data) const
    {
        std::vector<uint8_t> counter(blockLength, 0);
        randomDataGenerator.GenerateRandomData(counter);

        std::vector<uint8_t> result = counter;
        result.resize(result.size() + data.size(), 0);

        mbedtls_aes_context ctx;
        mbedtls_aes_init(&ctx);
        int ret = mbedtls_aes_setkey_enc(&ctx, key.begin(), key.size() * 8);
        really_assert(ret == 0);

        size_t offset = 0;
        std::array<uint8_t, blockLength> stream_block = {};
        ret = mbedtls_aes_crypt_ctr(&ctx, data.size(), &offset, counter.data(), stream_block.data(), data.data(), result.data() + blockLength);
        mbedtls_aes_free(&ctx);
        if (ret != 0)
            throw std::runtime_error("AES encryption failed");

        if (!CheckDecryption(data, result))
            throw std::runtime_error("AES decryption check failed");

        return result;
    }

    bool ImageEncryptorAes::CheckDecryption(const std::vector<uint8_t>& original, const std::vector<uint8_t>& encrypted) const
    {
        std::vector<uint8_t> counter(encrypted.begin(), encrypted.begin() + blockLength);
        std::vector<uint8_t> currentStreamBlock(counter.size(), 0);
        std::size_t currentStreamBlockOffset = currentStreamBlock.size();

        std::vector<uint8_t> decrypted(encrypted.begin() + blockLength, encrypted.end());
        infra::ByteRange data(decrypted.data(), decrypted.data() + decrypted.size());
        AES128_Context context;
        if (!data.empty())
        {
            if (key.size() < blockLength)
                return false;
            AES128_init(&context, key.begin());
        }
        while (!data.empty())
        {
            if (currentStreamBlockOffset == currentStreamBlock.size())
            {
                AES128_ECB_encrypt_context(&context, counter.data(), currentStreamBlock.data());
                currentStreamBlockOffset = 0;

                for (std::size_t i = counter.size(); i != 0; --i)
                    if (++counter[i - 1] != 0)
                        break;
            }

            data.front() ^= currentStreamBlock[currentStreamBlockOffset];
            data.pop_front();
            ++currentStreamBlockOffset;
        }

        return mbedtls_aes_self_test(0) == 0 && decrypted == original;
    }
}
