#include "protobuf/echo/test_doubles/ServiceStub.hpp"

namespace services
{
    Message::Message(uint32_t value)
        : value(value)
    {}

    void Message::Serialize(infra::ProtoFormatter& formatter) const
    {
        SerializeField(services::ProtoInt32(), formatter, value, 1);
    }

    uint32_t& Message::Get(std::integral_constant<uint32_t, 0>)
    {
        return value;
    }

    const uint32_t& Message::Get(std::integral_constant<uint32_t, 0>) const
    {
        return value;
    }

    const uint32_t& Message::GetDecayed(std::integral_constant<uint32_t, 0>) const
    {
        return value;
    }

    MessageBytes::MessageBytes(infra::ConstByteRange value)
        : value(value.begin(), value.end())
    {}

    void MessageBytes::Serialize(infra::ProtoFormatter& formatter) const
    {
        SerializeField(services::ProtoBytes<4>(), formatter, value, 1);
    }

    infra::BoundedVector<uint8_t>& MessageBytes::Get(std::integral_constant<uint32_t, 0>)
    {
        return value;
    }

    const infra::BoundedVector<uint8_t>& MessageBytes::Get(std::integral_constant<uint32_t, 0>) const
    {
        return value;
    }

    const infra::BoundedVector<uint8_t>& MessageBytes::GetDecayed(std::integral_constant<uint32_t, 0>) const
    {
        return value;
    }

    MessageRepeatedMessage::MessageRepeatedMessage(infra::MemoryRange<const Message> value)
        : value(value.begin(), value.end())
    {}

    void MessageRepeatedMessage::Serialize(infra::ProtoFormatter& formatter) const
    {
        SerializeField(services::ProtoRepeated<4, services::ProtoMessage<Message>>(), formatter, value, 1);
    }

    const infra::BoundedVector<Message>& MessageRepeatedMessage::Get(std::integral_constant<uint32_t, 0>) const
    {
        return value;
    }

    ServiceStub::ServiceStub(Echo& echo)
        : ServiceStub(echo, echo.ChannelForService(serviceId))
    {}

    ServiceStub::ServiceStub(Echo& echo, EchoChannel channel)
        : Service(echo, channel)
    {}

    bool ServiceStub::AcceptsService(uint32_t id) const
    {
        return id == serviceId;
    }

    infra::SharedPtr<MethodDeserializer> ServiceStub::StartMethod(uint32_t serviceId, uint32_t methodId, uint32_t size, const services::EchoErrorPolicy& errorPolicy)
    {
        switch (methodId)
        {
            case idMethod:
                return Rpc().SerializerFactory(Channel()).MakeDeserializer<Message, uint32_t>(infra::Function<void(uint32_t)>([this](uint32_t v)
                    {
                        Method(v);
                    }));
            case idMethodNoParameter:
                return Rpc().SerializerFactory(Channel()).MakeDeserializer<EmptyMessage>(infra::Function<void()>([this]()
                    {
                        MethodNoParameter();
                    }));
            case idMethodBytes:
                return Rpc().SerializerFactory(Channel()).MakeDeserializer<MessageBytes, const infra::BoundedVector<uint8_t>&>(infra::Function<void(const infra::BoundedVector<uint8_t>&)>([this](const infra::BoundedVector<uint8_t>& v)
                    {
                        MethodBytes(v);
                    }));
            default:
                errorPolicy.MethodNotFound(serviceId, methodId);
                return Rpc().SerializerFactory(Channel()).MakeDummyDeserializer(Rpc(), Channel());
        }
    }

    ServiceStubProxy::ServiceStubProxy(services::Echo& echo)
        : ServiceStubProxy(echo, echo.ChannelForService(serviceId))
    {}

    ServiceStubProxy::ServiceStubProxy(services::Echo& echo, EchoChannel channel)
        : services::ServiceProxy(echo, maxMessageSize, channel)
    {}

    void ServiceStubProxy::Method(uint32_t value)
    {
        auto serializer = Rpc().SerializerFactory(Channel()).MakeSerializer<Message, uint32_t>(serviceId, idMethod, value);
        SetSerializer(serializer);
    }

    void ServiceStubProxy::MethodNoParameter()
    {
        auto serializer = Rpc().SerializerFactory(Channel()).MakeSerializer<EmptyMessage>(serviceId, idMethodNoParameter);
        SetSerializer(serializer);
    }

    void ServiceStubProxy::MethodBytes(infra::ConstByteRange data)
    {
        auto serializer = Rpc().SerializerFactory(Channel()).MakeSerializer<MessageBytes>(serviceId, idMethodBytes, data);
        SetSerializer(serializer);
    }

    void ServiceStubProxy::MethodRepeatedMessage(infra::MemoryRange<const Message> values)
    {
        auto serializer = Rpc().SerializerFactory(Channel()).MakeSerializer<MessageRepeatedMessage>(serviceId, idMethodRepeatedMessage, values);
        SetSerializer(serializer);
    }
}
