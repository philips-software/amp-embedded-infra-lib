#include "services/util/Sha256MbedTls.hpp"
#include "infra/util/ReallyAssert.hpp"
#include "psa/crypto.h"

namespace services
{
    std::array<uint8_t, 32> Sha256MbedTls::Calculate(infra::ConstByteRange input) const
    {
        std::array<uint8_t, 32> output;
        std::size_t outputLength = 0;

        really_assert(psa_hash_compute(PSA_ALG_SHA_256, input.begin(), input.size(), output.data(), output.size(), &outputLength) == PSA_SUCCESS);

        return output;
    }
}
