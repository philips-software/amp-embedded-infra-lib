#include "services/mbedtls_adapter/MbedTlsAdapter.hpp"
#include "infra/util/ReallyAssert.hpp"
#include "psa/crypto.h"

#if !defined(EMIL_HOST_BUILD) and defined(EMIL_MBEDTLS_CUSTOM_ENTROPY) and EMIL_MBEDTLS_CUSTOM_ENTROPY
#include "mbedtls/platform.h"

extern "C" int mbedtls_platform_get_entropy(psa_driver_get_entropy_flags_t flags, size_t* estimate_bits, unsigned char* output, size_t output_size)
{
    if (flags != 0)
        return PSA_ERROR_NOT_SUPPORTED;

    really_assert(services::MbedTlsAdapter::InstanceSet());
    services::MbedTlsAdapter::Instance().RandomDataGenerator().GenerateRandomData(infra::ByteRange(output, output + output_size));
    *estimate_bits = 8 * output_size;

    return 0;
}
#endif

namespace services
{
    MbedTlsAdapter::MbedTlsAdapter(hal::SynchronousRandomDataGenerator& randomDataGenerator)
        : randomDataGenerator(randomDataGenerator)
    {
        really_assert(psa_crypto_init() == PSA_SUCCESS);
    }

    hal::SynchronousRandomDataGenerator& MbedTlsAdapter::RandomDataGenerator() const
    {
        return randomDataGenerator;
    }
}
