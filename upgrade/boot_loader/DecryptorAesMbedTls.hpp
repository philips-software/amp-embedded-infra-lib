#ifndef UPGRADE_DECRYPTOR_AES_MBED_TLS_HPP
#define UPGRADE_DECRYPTOR_AES_MBED_TLS_HPP

#include "infra/util/BoundedVector.hpp"
#include "psa/crypto.h"
#include "upgrade/boot_loader/Decryptor.hpp"

namespace application
{
    class DecryptorAesMbedTls
        : public Decryptor
    {
    public:
        static const std::size_t blockLength = 16;
        static constexpr std::size_t maxKeyLength = 32;

        explicit DecryptorAesMbedTls(infra::ConstByteRange key);
        DecryptorAesMbedTls(const DecryptorAesMbedTls& other) = delete;
        DecryptorAesMbedTls& operator=(const DecryptorAesMbedTls& other) = delete;
        ~DecryptorAesMbedTls();

        infra::ByteRange StateBuffer() override;
        void Reset() override;
        void DecryptPart(infra::ByteRange data) override;
        bool DecryptAndAuthenticate(infra::ByteRange data) override;

    private:
        void ImportKey();
        void NextStreamBlock();

    private:
        infra::BoundedVector<uint8_t>::WithMaxSize<maxKeyLength> keyMaterial;
        psa_key_id_t key = PSA_KEY_ID_NULL;
        size_t currentStreamBlockOffset = 0;
        std::array<uint8_t, blockLength> currentStreamBlock;
        std::array<uint8_t, blockLength> counter;
    };
}

#endif
