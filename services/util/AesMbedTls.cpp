#include "services/util/AesMbedTls.hpp"
#include "infra/util/ReallyAssert.hpp"

namespace services
{
    Aes128CtrMbedTls::Aes128CtrMbedTls()
    {
        really_assert(psa_crypto_init() == PSA_SUCCESS);
    }

    Aes128CtrMbedTls::~Aes128CtrMbedTls()
    {
        psa_destroy_key(key);
    }

    void Aes128CtrMbedTls::SetKey(const std::array<uint8_t, 16>& key)
    {
        psa_destroy_key(this->key);

        psa_key_attributes_t attributes = PSA_KEY_ATTRIBUTES_INIT;
        psa_set_key_type(&attributes, PSA_KEY_TYPE_AES);
        psa_set_key_bits(&attributes, key.size() * 8);
        psa_set_key_usage_flags(&attributes, PSA_KEY_USAGE_ENCRYPT);
        psa_set_key_algorithm(&attributes, PSA_ALG_ECB_NO_PADDING);
        really_assert(psa_import_key(&attributes, key.data(), key.size(), &this->key) == PSA_SUCCESS);
    }

    void Aes128CtrMbedTls::Encrypt(std::array<uint8_t, 16>& counter, infra::ConstByteRange input, infra::ByteRange output)
    {
        really_assert(output.size() >= input.size());

        std::array<uint8_t, 16> streamBlock;
        for (std::size_t index = 0; index != input.size(); ++index)
        {
            if (index % streamBlock.size() == 0)
            {
                std::size_t length = 0;
                really_assert(psa_cipher_encrypt(key, PSA_ALG_ECB_NO_PADDING, counter.data(), counter.size(), streamBlock.data(), streamBlock.size(), &length) == PSA_SUCCESS);

                for (auto byte = counter.rbegin(); byte != counter.rend(); ++byte)
                    if (++*byte != 0)
                        break;
            }

            output[index] = input[index] ^ streamBlock[index % streamBlock.size()];
        }
    }
}
