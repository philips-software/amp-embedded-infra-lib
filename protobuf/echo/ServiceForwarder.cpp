#include "protobuf/echo/ServiceForwarder.hpp"
#include "infra/syntax/ProtoFormatter.hpp"

namespace services
{
    ServiceForwarderBase::ServiceForwarderBase(Echo& echo, EchoChannel serviceChannel, Echo& forwardTo, EchoChannel proxyChannel)
        : Service(echo, serviceChannel)
        , ServiceProxy(forwardTo, 0, proxyChannel)
    {}

    infra::SharedPtr<MethodDeserializer> ServiceForwarderBase::StartMethod(uint32_t serviceId, uint32_t methodId, uint32_t size, const EchoErrorPolicy& errorPolicy)
    {
        forwardingServiceId = serviceId;
        forwardingMethodId = methodId;
        forwardingSize = size;
        processedSize = 0;
        sentHeader = false;

        RequestSend([this]()
            {
                SetSerializer(infra::UnOwnedSharedPtr(static_cast<MethodSerializer&>(*this)));
            },
            size);

        return infra::UnOwnedSharedPtr(static_cast<MethodDeserializer&>(*this));
    }

    void ServiceForwarderBase::MethodContents(infra::SharedPtr<infra::StreamReaderWithRewinding>&& reader)
    {
        contentsReader = std::move(reader);
        Transfer();
    }

    void ServiceForwarderBase::ExecuteMethod()
    {
        MethodDone();
    }

    bool ServiceForwarderBase::Failed() const
    {
        return false;
    }

    bool ServiceForwarderBase::Serialize(infra::SharedPtr<infra::StreamWriter>&& writer)
    {
        contentsWriter = std::move(writer);

        auto partlySent = (processedSize + AvailableForPayload()) < forwardingSize;

        Transfer();

        return partlySent;
    }

    void ServiceForwarderBase::Transfer()
    {
        if (!sentHeader)
        {
            if (contentsWriter == nullptr)
                return;

            infra::DataOutputStream::WithErrorPolicy stream(*contentsWriter);

            infra::ProtoFormatter formatter(stream);
            formatter.PutVarInt(forwardingServiceId);
            formatter.PutLengthDelimitedSize(forwardingSize, forwardingMethodId);

            sentHeader = true;
        }

        infra::StreamErrorPolicy errorPolicy;

        while (processedSize != forwardingSize && contentsWriter != nullptr && contentsReader != nullptr)
        {
            auto range = contentsReader->ExtractContiguousRange(std::min<std::size_t>(forwardingSize - processedSize, contentsWriter->Available()));

            contentsWriter->Insert(range, errorPolicy);
            processedSize += range.size();

            if (contentsWriter->Empty() || contentsReader->Empty())
                break;
        }

        if (processedSize == forwardingSize || (contentsWriter != nullptr && contentsWriter->Empty()))
            contentsWriter = nullptr;
        if (processedSize == forwardingSize || (contentsReader != nullptr && contentsReader->Empty()))
            contentsReader = nullptr;
    }

    std::size_t ServiceForwarderBase::AvailableForPayload() const
    {
        auto available = contentsWriter->Available();

        if (sentHeader)
            return available;

        auto headerSize = infra::MaxVarIntSize(forwardingServiceId) + infra::MaxVarIntSize((forwardingMethodId << 3) | 2) + infra::MaxVarIntSize(forwardingSize);

        if (headerSize > available)
            return 0;

        return available - headerSize;
    }

    ServiceForwarderAll::ServiceForwarderAll(Echo& echo, Echo& forwardTo)
        : ServiceForwarderBase(echo, EchoChannel::red, forwardTo, EchoChannel::red)
    {}

    bool ServiceForwarderAll::AcceptsService(uint32_t id) const
    {
        return true;
    }

    ServiceForwarder::ServiceForwarder(Echo& echo, uint32_t id, Echo& forwardTo)
        : ServiceForwarderBase(echo, echo.ChannelForService(id), forwardTo, forwardTo.ChannelForService(id))
        , serviceId(id)
    {}

    bool ServiceForwarder::AcceptsService(uint32_t id) const
    {
        return serviceId == id;
    }
}
