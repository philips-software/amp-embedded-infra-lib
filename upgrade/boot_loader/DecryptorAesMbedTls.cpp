#include "upgrade/boot_loader/DecryptorAesMbedTls.hpp"
#include "infra/util/ReallyAssert.hpp"

namespace application
{
    DecryptorAesMbedTls::DecryptorAesMbedTls(infra::ConstByteRange key)
        : currentStreamBlock()
        , counter()
    {
        really_assert(psa_crypto_init() == PSA_SUCCESS);

        psa_key_attributes_t attributes = PSA_KEY_ATTRIBUTES_INIT;
        psa_set_key_type(&attributes, PSA_KEY_TYPE_AES);
        psa_set_key_bits(&attributes, key.size() * 8);
        psa_set_key_usage_flags(&attributes, PSA_KEY_USAGE_ENCRYPT);
        psa_set_key_algorithm(&attributes, PSA_ALG_ECB_NO_PADDING);

        // An invalid key is only an error when data is decrypted; unencrypted packs never use the decryptor
        if (psa_import_key(&attributes, key.begin(), key.size(), &this->key) != PSA_SUCCESS)
            this->key = PSA_KEY_ID_NULL;
    }

    DecryptorAesMbedTls::~DecryptorAesMbedTls()
    {
        psa_destroy_key(key);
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
        for (auto& byte : data)
        {
            if (currentStreamBlockOffset == 0)
                NextStreamBlock();

            byte ^= currentStreamBlock[currentStreamBlockOffset];
            currentStreamBlockOffset = (currentStreamBlockOffset + 1) % blockLength;
        }
    }

    bool DecryptorAesMbedTls::DecryptAndAuthenticate(infra::ByteRange data)
    {
        DecryptPart(data);

        return true;
    }

    void DecryptorAesMbedTls::NextStreamBlock()
    {
        really_assert(key != PSA_KEY_ID_NULL);

        std::size_t length = 0;
        really_assert(psa_cipher_encrypt(key, PSA_ALG_ECB_NO_PADDING, counter.data(), counter.size(), currentStreamBlock.data(), currentStreamBlock.size(), &length) == PSA_SUCCESS);

        for (auto byte = counter.rbegin(); byte != counter.rend(); ++byte)
            if (++*byte != 0)
                break;
    }
}
