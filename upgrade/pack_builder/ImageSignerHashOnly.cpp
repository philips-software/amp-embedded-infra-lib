#include "upgrade/pack_builder/ImageSignerHashOnly.hpp"
#include "psa/crypto.h"
#include <stdexcept>

namespace application
{
    uint16_t ImageSignerHashOnly::SignatureMethod() const
    {
        return signatureMethod;
    }

    uint16_t ImageSignerHashOnly::SignatureLength() const
    {
        return static_cast<uint16_t>(hash.size());
    }

    std::vector<uint8_t> ImageSignerHashOnly::ImageSignature(const std::vector<uint8_t>& image)
    {
        CalculateSha256(image);

        return { hash.begin(), hash.end() };
    }

    bool ImageSignerHashOnly::CheckSignature(const std::vector<uint8_t>& signature, const std::vector<uint8_t>& image)
    {
        return signature == ImageSignature(image);
    }

    void ImageSignerHashOnly::CalculateSha256(const std::vector<uint8_t>& image)
    {
        std::size_t hashLength = 0;
        if (psa_hash_compute(PSA_ALG_SHA_256, image.data(), image.size(), hash.data(), hash.size(), &hashLength) != PSA_SUCCESS)
            throw std::runtime_error("SHA-256 calculation failed");
    }
}
