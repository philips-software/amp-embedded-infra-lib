#ifndef PROTOBUF_TEST_SERVICE_STUB_HPP
#define PROTOBUF_TEST_SERVICE_STUB_HPP

#include "protobuf/echo/Echo.hpp"
#include "gmock/gmock.h"

namespace services
{
    struct Message
    {
    public:
        static const uint32_t numberOfFields = 1;
        template<std::size_t fieldIndex>
        using ProtoType = ProtoUInt32;
        template<std::size_t fieldIndex>
        using Type = uint32_t;
        template<std::size_t fieldIndex>
        using DecayedType = uint32_t;
        template<std::size_t fieldIndex>
        static const uint32_t fieldNumber = 1;

    public:
        Message() = default;
        Message(uint32_t value);

        void Serialize(infra::ProtoFormatter& formatter) const;

        uint32_t& Get(std::integral_constant<uint32_t, 0>);
        const uint32_t& Get(std::integral_constant<uint32_t, 0>) const;
        const uint32_t& GetDecayed(std::integral_constant<uint32_t, 0>) const;

    public:
        uint32_t value = 0;
    };

    struct MessageBytes
    {
    public:
        static const uint32_t numberOfFields = 1;
        template<std::size_t fieldIndex>
        using ProtoType = ProtoBytes<4>;
        template<std::size_t fieldIndex>
        using Type = infra::BoundedVector<uint8_t>::WithMaxSize<64>;
        template<std::size_t fieldIndex>
        using DecayedType = uint32_t;
        template<std::size_t fieldIndex>
        static const uint32_t fieldNumber = 1;

    public:
        MessageBytes() = default;
        MessageBytes(infra::ConstByteRange value);

        void Serialize(infra::ProtoFormatter& formatter) const;

        infra::BoundedVector<uint8_t>& Get(std::integral_constant<uint32_t, 0>);
        const infra::BoundedVector<uint8_t>& Get(std::integral_constant<uint32_t, 0>) const;
        const infra::BoundedVector<uint8_t>& GetDecayed(std::integral_constant<uint32_t, 0>) const;

    public:
        Type<0> value = 0;
    };

    struct MessageRepeatedMessage
    {
    public:
        static const uint32_t numberOfFields = 1;
        template<std::size_t fieldIndex>
        using ProtoType = ProtoRepeated<4, ProtoMessage<Message>>;
        template<std::size_t fieldIndex>
        using Type = infra::BoundedVector<Message>::WithMaxSize<4>;
        template<std::size_t fieldIndex>
        static const uint32_t fieldNumber = 1;

    public:
        explicit MessageRepeatedMessage(infra::MemoryRange<const Message> value);

        void Serialize(infra::ProtoFormatter& formatter) const;

        const infra::BoundedVector<Message>& Get(std::integral_constant<uint32_t, 0>) const;

    public:
        Type<0> value;
    };

    class ServiceStub
        : public services::Service
    {
    public:
        explicit ServiceStub(Echo& echo);
        ServiceStub(Echo& echo, EchoChannel channel);

        bool AcceptsService(uint32_t id) const override;

        MOCK_METHOD(void, Method, (uint32_t value));
        MOCK_METHOD(void, MethodNoParameter, ());
        MOCK_METHOD(void, MethodBytes, (const infra::BoundedVector<uint8_t>&));

    protected:
        infra::SharedPtr<MethodDeserializer> StartMethod(uint32_t serviceId, uint32_t methodId, uint32_t size, const services::EchoErrorPolicy& errorPolicy) override;

    public:
        static const uint32_t serviceId = 1;
        static const uint32_t idMethod = 1;
        static const uint32_t idMethodNoParameter = 3;
        static const uint32_t idMethodBytes = 4;
        static const uint32_t maxMessageSize = 78;

    public:
        using MethodTypeList = infra::List<Message, MessageBytes, EmptyMessage>;
    };

    class ServiceStubProxy
        : public services::ServiceProxy
    {
    public:
        explicit ServiceStubProxy(services::Echo& echo);
        ServiceStubProxy(services::Echo& echo, EchoChannel channel);

    public:
        void Method(uint32_t value);
        void MethodNoParameter();
        void MethodBytes(infra::ConstByteRange data);
        void MethodRepeatedMessage(infra::MemoryRange<const Message> values);

    public:
        static constexpr uint32_t serviceId = 1;
        static constexpr uint32_t idMethod = 1;
        static const uint32_t idMethodNoParameter = 3;
        static const uint32_t idMethodBytes = 4;
        static const uint32_t idMethodRepeatedMessage = 5;
        static constexpr uint32_t maxMessageSize = 78;

    public:
        using MethodTypeList = infra::List<Message, MessageBytes, MessageRepeatedMessage, EmptyMessage>;
    };
}

#endif
