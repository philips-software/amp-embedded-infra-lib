#include "services/tracer/TracingEchoInstantiation.hpp"

namespace main_
{
    TracingEchoOnSesame::TracingEchoOnSesame(Sesame::StorageBase& storage, hal::BufferedSerialCommunication& serialCommunication, services::MethodSerializerFactory& redSerializerFactory, services::MethodSerializerFactory& blueSerializerFactory, services::Tracer& tracer)
        : cobs(storage.cobsSendMessage, storage.cobsReceivedMessage, serialCommunication)
        , windowed(storage.windowedRedReceivedMessage, storage.windowedBlueReceivedMessage, storage.windowedReceiveBuffers, cobs)
        , echo(redSerializerFactory, blueSerializerFactory, services::echoErrorPolicyAbort, tracer, windowed)
    {}

    void TracingEchoOnSesame::Reset()
    {
        echo.Reset();
    }

    void TracingEchoOnSesame::Stop(const infra::Function<void()>& onDone)
    {
        this->onStopDone = onDone;
        cobs.Stop([this]()
            {
                windowed.ResetReading();
                this->onStopDone();
            });
    }
}
