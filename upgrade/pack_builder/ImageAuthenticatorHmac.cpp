#include "upgrade/pack_builder/ImageAuthenticatorHmac.hpp"
#include "psa/crypto.h"
#include <stdexcept>

namespace application
{
    ImageAuthenticatorHmac::ImageAuthenticatorHmac(infra::ConstByteRange key)
        : key(key)
    {}

    std::vector<uint8_t> ImageAuthenticatorHmac::GenerateMac(const std::vector<uint8_t>& data) const
    {
        if (psa_crypto_init() != PSA_SUCCESS)
            throw std::runtime_error("PSA crypto initialization failed");

        psa_key_attributes_t attributes = PSA_KEY_ATTRIBUTES_INIT;
        psa_set_key_type(&attributes, PSA_KEY_TYPE_HMAC);
        psa_set_key_usage_flags(&attributes, PSA_KEY_USAGE_SIGN_MESSAGE);
        psa_set_key_algorithm(&attributes, PSA_ALG_HMAC(PSA_ALG_SHA_256));

        psa_key_id_t keyId = PSA_KEY_ID_NULL;
        if (psa_import_key(&attributes, key.begin(), key.size(), &keyId) != PSA_SUCCESS)
            throw std::runtime_error("HMAC key import failed");

        std::vector<uint8_t> mac(32, 0);
        std::size_t macLength = 0;
        auto status = psa_mac_compute(keyId, PSA_ALG_HMAC(PSA_ALG_SHA_256), data.data(), data.size(), mac.data(), mac.size(), &macLength);
        psa_destroy_key(keyId);

        if (status != PSA_SUCCESS)
            throw std::runtime_error("HMAC calculation failed");

        return mac;
    }
}
