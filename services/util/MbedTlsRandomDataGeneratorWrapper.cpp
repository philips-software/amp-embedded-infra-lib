#include "services/util/MbedTlsRandomDataGeneratorWrapper.hpp"
#include "hal/synchronous_interfaces/SynchronousRandomDataGenerator.hpp"
#include "infra/util/ReallyAssert.hpp"
#include "mbedtls/version.h"

#if !defined(EMIL_HOST_BUILD) && defined(EMIL_MBEDTLS_CUSTOM_ENTROPY) && EMIL_MBEDTLS_CUSTOM_ENTROPY
#if MBEDTLS_VERSION_MAJOR >= 4
#include "mbedtls/platform.h"
#include <limits>
#endif

namespace
{
    void GenerateEntropy(unsigned char* output, std::size_t size)
    {
        really_assert(services::MbedTlsAdapter::InstanceSet());
        services::MbedTlsAdapter::Instance().RandomDataGenerator().GenerateRandomData(infra::ByteRange(output, output + size));
    }
}

#if MBEDTLS_VERSION_MAJOR >= 4
extern "C" int mbedtls_platform_get_entropy(psa_driver_get_entropy_flags_t flags, std::size_t* estimateBits, unsigned char* output, std::size_t size)
{
    if (flags != 0)
        return PSA_ERROR_NOT_SUPPORTED;
    if (size > std::numeric_limits<std::size_t>::max() / 8)
        return PSA_ERROR_INSUFFICIENT_ENTROPY;

    GenerateEntropy(output, size);
    *estimateBits = size * 8;
    return 0;
}
#else
extern "C" int mbedtls_hardware_poll(void*, unsigned char* output, std::size_t size, std::size_t* outputSize)
{
    GenerateEntropy(output, size);
    *outputSize = size;
    return 0;
}
#endif
#endif

namespace services
{
    int MbedTlsRandomDataGeneratorWrapper(void* data, unsigned char* output, std::size_t size)
    {
        reinterpret_cast<hal::SynchronousRandomDataGenerator*>(data)->GenerateRandomData(infra::ByteRange(output, output + size));
        return 0;
    }

    MbedTlsAdapter::MbedTlsAdapter(hal::SynchronousRandomDataGenerator& randomDataGenerator)
        : randomDataGenerator(randomDataGenerator)
    {}

    hal::SynchronousRandomDataGenerator& MbedTlsAdapter::RandomDataGenerator() const
    {
        return randomDataGenerator;
    }
}
