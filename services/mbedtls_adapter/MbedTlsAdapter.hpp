#ifndef SERVICES_MBEDTLS_ADAPTER_HPP
#define SERVICES_MBEDTLS_ADAPTER_HPP

#include "hal/synchronous_interfaces/SynchronousRandomDataGenerator.hpp"
#include "infra/util/InterfaceConnector.hpp"

namespace services
{
    // Provides the entropy source of the PSA random generator when EMIL_MBEDTLS_CUSTOM_ENTROPY is enabled;
    // must be constructed before the first cryptographic operation
    class MbedTlsAdapter
        : public infra::InterfaceConnector<MbedTlsAdapter>
    {
    public:
        explicit MbedTlsAdapter(hal::SynchronousRandomDataGenerator& randomDataGenerator);

        hal::SynchronousRandomDataGenerator& RandomDataGenerator() const;

    private:
        hal::SynchronousRandomDataGenerator& randomDataGenerator;
    };
}

#endif
