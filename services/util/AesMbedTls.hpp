#ifndef SERVICES_AES_MBEDTLS_HPP
#define SERVICES_AES_MBEDTLS_HPP

#include "psa/crypto.h"
#include "services/util/Aes.hpp"

namespace services
{
    class Aes128CtrMbedTls
        : public Aes128Ctr
    {
    public:
        Aes128CtrMbedTls();
        ~Aes128CtrMbedTls() override;

        void SetKey(const std::array<uint8_t, 16>& key) override;
        void Encrypt(std::array<uint8_t, 16>& counter, infra::ConstByteRange input, infra::ByteRange output) override;

    private:
        psa_key_id_t key = PSA_KEY_ID_NULL;
    };
}

#endif
