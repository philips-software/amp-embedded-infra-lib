#include "services/util/EchoInstantiation.hpp"

namespace main_
{
    EchoOnSesame::EchoOnSesame(Sesame::StorageBase& storage, hal::BufferedSerialCommunication& serialCommunication, services::MethodSerializerFactory& redSerializerFactory, services::MethodSerializerFactory& blueSerializerFactory)
        : sesame(storage, serialCommunication)
        , echo(sesame.windowed, redSerializerFactory, blueSerializerFactory)
    {}

    void EchoOnSesame::Reset()
    {
        echo.Reset();
    }

    void EchoOnSesame::Stop(const infra::Function<void()>& onDone)
    {
        sesame.Stop(onDone);
    }
}
