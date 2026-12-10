#ifndef PROTOBUF_ECHO_HPP
#define PROTOBUF_ECHO_HPP

#include "infra/util/AutoResetFunction.hpp"
#include "infra/util/Function.hpp"
#include "infra/util/MemoryRange.hpp"
#include "infra/util/Observer.hpp"
#include "protobuf/echo/EchoErrorPolicy.hpp"
#include "protobuf/echo/Serialization.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace services
{
    enum class EchoChannel : uint8_t
    {
        red = 0,
        blue = 1
    };

    class EchoChannelRouting
    {
    protected:
        EchoChannelRouting() = default;
        EchoChannelRouting(const EchoChannelRouting& other) = delete;
        EchoChannelRouting& operator=(const EchoChannelRouting& other) = delete;
        ~EchoChannelRouting() = default;

    public:
        virtual EchoChannel ChannelForService(uint32_t serviceId) const = 0;
    };

    class EchoChannelRoutingAllRed
        : public EchoChannelRouting
    {
    public:
        EchoChannel ChannelForService(uint32_t serviceId) const override;
    };

    extern const EchoChannelRoutingAllRed echoChannelRoutingAllRed;

    struct EchoChannelRoute
    {
        uint32_t serviceId;
        EchoChannel channel;
    };

    class EchoChannelRoutingTable
        : public EchoChannelRouting
    {
    public:
        explicit EchoChannelRoutingTable(infra::MemoryRange<const EchoChannelRoute> routes);

        EchoChannel ChannelForService(uint32_t serviceId) const override;

    private:
        infra::MemoryRange<const EchoChannelRoute> routes;
    };

    class Echo;
    class Service;
    class ServiceProxy;

    class Service
        : public infra::Observer<Service, Echo>
    {
    public:
        using infra::Observer<Service, Echo>::Observer;
        Service(Echo& echo, EchoChannel channel = EchoChannel::red);

        virtual bool AcceptsService(uint32_t id) const = 0;
        EchoChannel Channel() const;

        void MethodDone();
        virtual infra::SharedPtr<MethodDeserializer> StartMethod(uint32_t serviceId, uint32_t methodId, uint32_t size, const EchoErrorPolicy& errorPolicy) = 0;

    protected:
        Echo& Rpc();

    private:
        EchoChannel channel = EchoChannel::red;
    };

    class ServiceProxy
        : public infra::IntrusiveList<ServiceProxy>::NodeType
    {
    public:
        ServiceProxy(Echo& echo, uint32_t maxMessageSize, EchoChannel channel = EchoChannel::red);

        Echo& Rpc();
        virtual void RequestSend(infra::Function<void()> onGranted);
        virtual void RequestSend(infra::Function<void()> onGranted, uint32_t requestedSize);
        virtual infra::SharedPtr<MethodSerializer> GrantSend();
        void CancelRequestSend();
        uint32_t MaxMessageSize() const;
        uint32_t CurrentRequestedSize() const;
        EchoChannel Channel() const;
        void SetSerializer(const infra::SharedPtr<MethodSerializer>& serializer);

    protected:
        virtual ~ServiceProxy();

    private:
        Echo& echo;
        uint32_t maxMessageSize;
        EchoChannel channel = EchoChannel::red;
        infra::AutoResetFunction<void()> onGranted;
        uint32_t currentRequestedSize = 0;
        infra::SharedPtr<MethodSerializer> methodSerializer;
    };

    class EchoPolicy
    {
    public:
        EchoPolicy() = default;
        EchoPolicy(const EchoPolicy& other) = delete;
        EchoPolicy& operator=(const EchoPolicy& other) = delete;
        ~EchoPolicy() = default;

        virtual void RequestSend(ServiceProxy& proxy, const infra::Function<void(ServiceProxy& proxy)>& onRequest);
        virtual void GrantingSend(ServiceProxy& proxy);
        virtual bool PendingRequestSend(ServiceProxy& proxy) const;
        virtual void CancelRequestSend(ServiceProxy& proxy);
    };

    class Echo
        : public infra::Subject<Service>
    {
    public:
        virtual void RequestSend(ServiceProxy& serviceProxy) = 0;
        virtual void ServiceDone(EchoChannel channel) = 0;
        virtual void CancelRequestSend(ServiceProxy& serviceProxy) = 0;
        virtual services::MethodSerializerFactory& SerializerFactory(EchoChannel channel) = 0;
        virtual void SetPolicy(EchoPolicy& policy) = 0;
        virtual EchoChannel ChannelForService(uint32_t serviceId) const = 0;
    };

    class EchoInitialization;

    class EchoInitializationObserver
        : public infra::Observer<EchoInitializationObserver, EchoInitialization>
    {
    public:
        using infra::Observer<EchoInitializationObserver, EchoInitialization>::Observer;

        virtual void Reset() = 0;
        virtual void Initialized() = 0;
    };

    class EchoInitialization
        : public infra::Subject<EchoInitializationObserver>
    {};

    template<EchoChannel Channel, class... ServicesAndProxies>
    struct EchoChannelServices
    {
        static constexpr EchoChannel channel = Channel;
        static constexpr std::array<EchoChannelRoute, sizeof...(ServicesAndProxies)> routes{ { { ServicesAndProxies::serviceId, Channel }... } };
    };

    template<EchoChannel Channel, class... ForwardedServices>
    struct EchoChannelForwardedServices
    {
        static constexpr EchoChannel channel = Channel;
        static constexpr std::array<EchoChannelRoute, sizeof...(ForwardedServices)> routes{ { { ForwardedServices::serviceId, Channel }... } };
    };

    namespace detail
    {
        template<class... Types>
        struct EchoTypeList
        {};

        template<class... Lists>
        struct EchoConcatTypeLists;

        template<>
        struct EchoConcatTypeLists<>
        {
            using Type = EchoTypeList<>;
        };

        template<class... Types>
        struct EchoConcatTypeLists<EchoTypeList<Types...>>
        {
            using Type = EchoTypeList<Types...>;
        };

        template<class... Left, class... Right, class... Lists>
        struct EchoConcatTypeLists<EchoTypeList<Left...>, EchoTypeList<Right...>, Lists...>
        {
            using Type = typename EchoConcatTypeLists<EchoTypeList<Left..., Right...>, Lists...>::Type;
        };

        template<EchoChannel Channel, bool Proxies, class ChannelServices>
        struct EchoSelect;

        template<EchoChannel Channel, bool Proxies, EchoChannel ServicesChannel, class... ServicesAndProxies>
        struct EchoSelect<Channel, Proxies, EchoChannelServices<ServicesChannel, ServicesAndProxies...>>
        {
            using Type = typename EchoConcatTypeLists<std::conditional_t<Channel == ServicesChannel && std::is_base_of_v<ServiceProxy, ServicesAndProxies> == Proxies, EchoTypeList<ServicesAndProxies>, EchoTypeList<>>...>::Type;
        };

        template<EchoChannel Channel, bool Proxies, EchoChannel ForwardedChannel, class... ForwardedServices>
        struct EchoSelect<Channel, Proxies, EchoChannelForwardedServices<ForwardedChannel, ForwardedServices...>>
        {
            using Type = EchoTypeList<>;
        };

        template<class Services, class Proxies>
        struct EchoSerializerFactoryFor;

        template<class... Services, class... Proxies>
        struct EchoSerializerFactoryFor<EchoTypeList<Services...>, EchoTypeList<Proxies...>>
        {
            using Type = typename MethodSerializerFactory::ForServices<Services...>::template AndProxies<Proxies...>;
        };

        template<EchoChannel Channel, class... ChannelServices>
        using EchoSerializerFactory = typename EchoSerializerFactoryFor<
            typename EchoConcatTypeLists<typename EchoSelect<Channel, false, ChannelServices>::Type...>::Type,
            typename EchoConcatTypeLists<typename EchoSelect<Channel, true, ChannelServices>::Type...>::Type>::Type;

        template<class ChannelServices>
        struct EchoTypesOf;

        template<EchoChannel Channel, class... ServicesAndProxies>
        struct EchoTypesOf<EchoChannelServices<Channel, ServicesAndProxies...>>
        {
            using Type = EchoTypeList<ServicesAndProxies...>;
        };

        template<EchoChannel Channel, class... ForwardedServices>
        struct EchoTypesOf<EchoChannelForwardedServices<Channel, ForwardedServices...>>
        {
            using Type = EchoTypeList<ForwardedServices...>;
        };

        template<class List>
        struct EchoTypesAreUnique;

        template<>
        struct EchoTypesAreUnique<EchoTypeList<>>
            : std::true_type
        {};

        template<class Front, class... Tail>
        struct EchoTypesAreUnique<EchoTypeList<Front, Tail...>>
            : std::bool_constant<!(std::is_same_v<Front, Tail> || ...) && EchoTypesAreUnique<EchoTypeList<Tail...>>::value>
        {};

        template<std::size_t... Sizes>
        constexpr std::array<EchoChannelRoute, (Sizes + ... + 0)> ConcatenateRoutes(const std::array<EchoChannelRoute, Sizes>&... routes)
        {
            std::array<EchoChannelRoute, (Sizes + ... + 0)> result{};
            std::size_t index = 0;

            auto append = [&result, &index](const auto& source)
            {
                for (const auto& route : source)
                    result[index++] = route;
            };

            (append(routes), ...);
            return result;
        }

        template<std::size_t Size>
        constexpr bool EachServiceOnOneChannel(const std::array<EchoChannelRoute, Size>& routes)
        {
            for (std::size_t i = 0; i != Size; ++i)
                for (std::size_t j = i + 1; j != Size; ++j)
                    if (routes[i].serviceId == routes[j].serviceId && routes[i].channel != routes[j].channel)
                        return false;

            return true;
        }
    }

    template<class... ChannelServices>
    struct EchoChannelRoutes
    {
        static constexpr auto table = detail::ConcatenateRoutes(ChannelServices::routes...);

        static_assert(detail::EchoTypesAreUnique<typename detail::EchoConcatTypeLists<typename detail::EchoTypesOf<ChannelServices>::Type...>::Type>::value, "A service or proxy is listed more than once");
        static_assert(detail::EachServiceOnOneChannel(table), "A service ID is routed to more than one channel");

        using RedSerializerFactory = detail::EchoSerializerFactory<EchoChannel::red, ChannelServices...>;
        using BlueSerializerFactory = detail::EchoSerializerFactory<EchoChannel::blue, ChannelServices...>;

        class Routing
            : public EchoChannelRoutingTable
        {
        public:
            Routing()
                : EchoChannelRoutingTable{ infra::MakeRange(table) }
            {}
        };
    };
}

#endif
