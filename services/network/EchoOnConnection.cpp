#include "services/network/EchoOnConnection.hpp"
#include "infra/util/SharedPtr.hpp"

namespace services
{
    void EchoOnConnection::SendStreamAvailable(infra::SharedPtr<infra::StreamWriter>&& writer)
    {
        EchoOnStreams::SendStreamAvailable(std::move(writer));
    }

    void EchoOnConnection::DataReceived()
    {
        if (reader.Allocatable())
        {
            auto readerPtr = reader.Emplace(ConnectionObserver::Subject().ReceiveStream(), *this);
            keepAliveWhileReading = ConnectionObserver::Subject().ObserverPtr();
            EchoOnStreams::DataReceived(infra::MakeContainedSharedObject(readerPtr->limitedReader, readerPtr));
        }
        else
            delayReceived = true;
    }

    void EchoOnConnection::RequestSendStream(std::size_t size, [[maybe_unused]] EchoChannel channel)
    {
        if (IsAttached())
            ConnectionObserver::Subject().RequestSendStream(std::min(size, ConnectionObserver::Subject().MaxSendStreamSize()));
    }

    EchoOnConnection::LimitedReader::LimitedReader(infra::SharedPtr<infra::StreamReaderWithRewinding>&& reader, EchoOnConnection& connection)
        : reader(std::move(reader))
        , limitedReader(*this->reader, this->reader->Available())
        , connection(connection)
    {}

    EchoOnConnection::LimitedReader::~LimitedReader()
    {
        if (connection.IsAttached())
            connection.ConnectionObserver::Subject().AckReceived();
    }
}
