#ifndef SERVICES_AES_MBEDTLS_HPP
#define SERVICES_AES_MBEDTLS_HPP

#include "mbedtls/version.h"
#include "services/util/Aes.hpp"

#if MBEDTLS_VERSION_MAJOR >= 4
#include "mbedtls/private/aes.h"
#else
#include "mbedtls/aes.h"
#endif

namespace services
{
    class Aes128CtrMbedTls
        : public Aes128Ctr
    {
    public:
        Aes128CtrMbedTls();

        void SetKey(const std::array<uint8_t, 16>& key) override;
        void Encrypt(std::array<uint8_t, 16>& counter, infra::ConstByteRange input, infra::ByteRange output) override;

    private:
        mbedtls_aes_context context;
    };
}

#endif
