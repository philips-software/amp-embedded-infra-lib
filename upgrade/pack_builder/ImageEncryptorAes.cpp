#include "upgrade/pack_builder/ImageEncryptorAes.hpp"
#include "psa/crypto.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <stdexcept>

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

        Encrypt(counter, data, infra::ByteRange(result.data() + blockLength, result.data() + result.size()));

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
        while (!data.empty())
        {
            if (currentStreamBlockOffset == currentStreamBlock.size())
            {
                AES128_ECB_encrypt(counter.data(), key.begin(), currentStreamBlock.data());
                currentStreamBlockOffset = 0;

                for (std::size_t i = counter.size(); i != 0; --i)
                    if (++counter[i - 1] != 0)
                        break;
            }

            data.front() ^= currentStreamBlock[currentStreamBlockOffset];
            data.pop_front();
            ++currentStreamBlockOffset;
        }

        return decrypted == original;
    }

    void ImageEncryptorAes::Encrypt(const std::vector<uint8_t>& counter, const std::vector<uint8_t>& data, infra::ByteRange output) const
    {
        if (psa_crypto_init() != PSA_SUCCESS)
            throw std::runtime_error("PSA crypto initialization failed");

        psa_key_attributes_t attributes = PSA_KEY_ATTRIBUTES_INIT;
        psa_set_key_type(&attributes, PSA_KEY_TYPE_AES);
        psa_set_key_bits(&attributes, key.size() * 8);
        psa_set_key_usage_flags(&attributes, PSA_KEY_USAGE_ENCRYPT);
        psa_set_key_algorithm(&attributes, PSA_ALG_CTR);

        psa_key_id_t keyId = PSA_KEY_ID_NULL;
        if (psa_import_key(&attributes, key.begin(), key.size(), &keyId) != PSA_SUCCESS)
            throw std::runtime_error("AES key import failed");

        psa_cipher_operation_t operation = PSA_CIPHER_OPERATION_INIT;
        std::size_t updateLength = 0;
        std::size_t finishLength = 0;
        auto status = psa_cipher_encrypt_setup(&operation, keyId, PSA_ALG_CTR);
        if (status == PSA_SUCCESS)
            status = psa_cipher_set_iv(&operation, counter.data(), counter.size());
        if (status == PSA_SUCCESS)
            status = psa_cipher_update(&operation, data.data(), data.size(), output.begin(), output.size(), &updateLength);
        if (status == PSA_SUCCESS)
            status = psa_cipher_finish(&operation, output.begin() + updateLength, output.size() - updateLength, &finishLength);

        psa_cipher_abort(&operation);
        psa_destroy_key(keyId);

        if (status != PSA_SUCCESS || updateLength + finishLength != data.size())
            throw std::runtime_error("AES encryption failed");
    }
}
