#ifndef MBED_TLS_RANDOM_DATA_GENERATOR_WRAPPER_HPP
#define MBED_TLS_RANDOM_DATA_GENERATOR_WRAPPER_HPP

#include "infra/util/InterfaceConnector.hpp"
#include <cstdlib>

namespace hal
{
    class SynchronousRandomDataGenerator;
}

namespace services
{
    int MbedTlsRandomDataGeneratorWrapper(void* data, unsigned char* output, std::size_t size);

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
