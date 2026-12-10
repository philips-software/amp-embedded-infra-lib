#include "protobuf/echo/test_doubles/EchoSingleLoopback.hpp"

namespace application
{
    void EchoSingleLoopback::RequestSendStream(std::size_t size, services::EchoChannel channel)
    {
        storage.clear();
        storage.resize(size);
        infra::ReConstruct(sendStream, infra::MakeRange(storage));
        SendStreamAvailable(sendStreamAccess.MakeShared(sendStream), channel);
    }

    EchoSingleLoopback::~EchoSingleLoopback()
    {
        Reset();
    }

    void EchoSingleLoopback::SendStreamFilled()
    {
        sending.push_back({ sendStream.Processed().begin(), sendStream.Processed().end() });

        TryForward();
    }

    void EchoSingleLoopback::TryForward()
    {
        if (reader.Allocatable() && !sending.empty())
        {
            sendingNow = sending.front();
            sending.pop_front();
            DataReceived(reader.Emplace(infra::MakeRange(sendingNow)));
        }
    }

    void EchoSingleLoopback::ReaderDone()
    {
        sendingNow.clear();
        TryForward();
    }
}
