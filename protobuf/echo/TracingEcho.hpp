#ifndef PROTOBUF_TRACING_ECHO_HPP
#define PROTOBUF_TRACING_ECHO_HPP

#include "infra/stream/BoundedVectorOutputStream.hpp"
#include "infra/util/IntrusiveForwardList.hpp"
#include "infra/util/SharedOptional.hpp"
#include "protobuf/echo/EchoOnStreams.hpp"
#include "services/tracer/Tracer.hpp"
#include <type_traits>

namespace services
{
    class ServiceTracer
        : public infra::IntrusiveForwardList<ServiceTracer>::NodeType
    {
    public:
        explicit ServiceTracer(uint32_t serviceId);

        uint32_t ServiceId() const;
        virtual void StartIncomingTrace(services::Tracer& tracer) const;
        virtual void StartOutgoingTrace(services::Tracer& tracer) const;
        virtual void TraceMethod(uint32_t methodId, infra::ProtoLengthDelimited& contents, services::Tracer& tracer) const = 0;

    private:
        uint32_t serviceId;
    };

    class ServiceNullTracer
        : public ServiceTracer
    {
    public:
        using ServiceTracer::ServiceTracer;

        void StartIncomingTrace(services::Tracer& tracer) const override;
        void StartOutgoingTrace(services::Tracer& tracer) const override;
    };

    void PrintField(bool value, services::Tracer& tracer);
    void PrintField(uint32_t value, services::Tracer& tracer);
    void PrintField(int32_t value, services::Tracer& tracer);
    void PrintField(uint64_t value, services::Tracer& tracer);
    void PrintField(int64_t value, services::Tracer& tracer);
    void PrintField(const infra::BoundedConstString& value, services::Tracer& tracer);
    void PrintField(const infra::BoundedVector<uint8_t>& value, services::Tracer& tracer);

    template<class T>
    void PrintField(T value, services::Tracer& tracer, typename std::enable_if<std::is_enum<T>::value>::type* = 0)
    {
        PrintField(static_cast<uint32_t>(value), tracer);
    }

    template<class T, std::size_t... I>
    void PrintSubFields(const T& value, services::Tracer& tracer, std::index_sequence<I...>)
    {
        (void)((PrintField(value.Get(std::integral_constant<uint32_t, I>()), tracer), true) && ...);
    }

    template<class T>
    void PrintField(const T& value, services::Tracer& tracer, typename T::template Type<0>* = 0)
    {
        tracer.Continue() << "{";
        PrintSubFields(value, tracer, std::make_index_sequence<T::numberOfFields>{});
        tracer.Continue() << "}";
    }

    template<class T>
    void PrintField(const infra::BoundedVector<T>& value, services::Tracer& tracer, typename T::template Type<0>* = 0)
    {
        tracer.Continue() << "[";
        for (auto& v : value)
        {
            if (&v != &value.front())
                tracer.Continue() << ", ";
            PrintField(v, tracer);
        }
        tracer.Continue() << "]";
    }

    namespace detail
    {
        class TracingEchoOnStreamsDescendantHelper
            : private MethodSerializer
            , private MethodDeserializer
        {
        public:
            TracingEchoOnStreamsDescendantHelper(services::Tracer& tracer, infra::IntrusiveForwardList<ServiceTracer>& services);

            void Reset();

            infra::SharedPtr<MethodSerializer> GrantSend(const infra::SharedPtr<MethodSerializer>& serializer);
            infra::SharedPtr<MethodDeserializer> StartingMethod(uint32_t serviceId, uint32_t methodId, infra::SharedPtr<MethodDeserializer>&& deserializer);
            void ReleaseDeserializer();

        private:
            // Implementation of MethodSerializer
            bool Serialize(infra::SharedPtr<infra::StreamWriter>&& writer) override;

            // Implementation of MethodDeserializer
            void MethodContents(infra::SharedPtr<infra::StreamReaderWithRewinding>&& reader) override;
            void ExecuteMethod() override;
            bool Failed() const override;

        private:
            void SendingMethod(uint32_t serviceId, uint32_t methodId, infra::ProtoLengthDelimited& contents) const;
            const ServiceTracer* FindService(uint32_t serviceId) const;
            void SerializationDone();
            bool TraceOneMessage();

        private:
            class TracingWriter
                : public infra::StreamWriter
            {
            public:
                TracingWriter(infra::SharedPtr<infra::StreamWriter>&& delegate, TracingEchoOnStreamsDescendantHelper& echo);

                // Implementation of StreamWriter
                void Insert(infra::ConstByteRange range, infra::StreamErrorPolicy& errorPolicy) override;
                std::size_t Available() const override;
                std::size_t ConstructSaveMarker() const override;
                std::size_t GetProcessedBytesSince(std::size_t marker) const override;
                infra::ByteRange SaveState(std::size_t marker) override;
                void RestoreState(infra::ByteRange range) override;
                infra::ByteRange Overwrite(std::size_t marker) override;

            private:
                infra::SharedPtr<infra::StreamWriter> delegate;
                infra::BoundedVectorStreamWriter writer;
                uint32_t& skipping;
                infra::ByteRange savedRange;
                infra::ByteRange savedDelegateRange;
            };

        private:
            services::Tracer& tracer;
            infra::IntrusiveForwardList<ServiceTracer>& services;

            infra::NotifyingSharedOptional<TracingWriter> tracingWriter{ [this]()
                {
                    SerializationDone();
                } };
            ;
            infra::SharedPtr<MethodSerializer> serializer;
            infra::AccessedBySharedPtr serializerAccess{ [this]()
                {
                    serializer = nullptr;
                } };
            infra::BoundedVector<uint8_t>::WithMaxSize<1024> writerBuffer;
            uint32_t skipping = 0;

            infra::SharedPtr<MethodDeserializer> deserializer;
            infra::AccessedBySharedPtr deserializerAccess{ [this]()
                {
                    deserializer = nullptr;
                } };
            infra::BoundedVector<uint8_t>::WithMaxSize<1024> readerBuffer;
            const ServiceTracer* receivingService;
            uint32_t receivingMethodId;
        };

        struct TracingEchoOnStreamsDescendantHelperHolder
        {
            explicit TracingEchoOnStreamsDescendantHelperHolder(services::Tracer& tracer)
                : redHelper(tracer, services)
                , blueHelper(tracer, services)
            {}

            void Reset()
            {
                redHelper.Reset();
                blueHelper.Reset();
            }

            void AddServiceTracer(ServiceTracer& service)
            {
                services.push_front(service);
            }

            void RemoveServiceTracer(const ServiceTracer& service)
            {
                services.erase_slow(service);
            }

            TracingEchoOnStreamsDescendantHelper& For(EchoChannel channel)
            {
                return channel == EchoChannel::blue ? blueHelper : redHelper;
            }

        protected:
            ~TracingEchoOnStreamsDescendantHelperHolder() = default;

        private:
            infra::IntrusiveForwardList<ServiceTracer> services;

        public:
            TracingEchoOnStreamsDescendantHelper redHelper;
            TracingEchoOnStreamsDescendantHelper blueHelper;
        };
    }

    class TracingEchoOnStreams
    {
    public:
        TracingEchoOnStreams() = default;
        TracingEchoOnStreams(const TracingEchoOnStreams& other) = delete;
        TracingEchoOnStreams& operator=(const TracingEchoOnStreams& other) = delete;
        ~TracingEchoOnStreams() = default;

        virtual void AddServiceTracer(ServiceTracer& service) = 0;
        virtual void RemoveServiceTracer(const ServiceTracer& service) = 0;
    };

    template<class Descendant>
    class TracingEchoOnStreamsDescendant
        : public TracingEchoOnStreams
        , private detail::TracingEchoOnStreamsDescendantHelperHolder // Precedes Descendant, so that helper outlives it
        , public Descendant
    {
    public:
        template<class... Args>
        TracingEchoOnStreamsDescendant(services::MethodSerializerFactory& serializerFactory, const EchoErrorPolicy& errorPolicy, services::Tracer& tracer, Args&&... args);
        template<class... Args>
        TracingEchoOnStreamsDescendant(services::MethodSerializerFactory& redSerializerFactory, services::MethodSerializerFactory& blueSerializerFactory, const services::EchoChannelRouting& routing, const EchoErrorPolicy& errorPolicy, services::Tracer& tracer, Args&&... args);

        void Reset() override;

        // Implementation of TracingEchoOnStreams
        void AddServiceTracer(ServiceTracer& service) override;
        void RemoveServiceTracer(const ServiceTracer& service) override;

    protected:
        // Implementation of EchoOnStreams
        infra::SharedPtr<MethodSerializer> GrantSend(services::ServiceProxy& proxy) override;
        infra::SharedPtr<MethodDeserializer> StartingMethod(EchoChannel channel, uint32_t serviceId, uint32_t methodId, infra::SharedPtr<MethodDeserializer>&& deserializer) override;
        void ReleaseDeserializer(EchoChannel channel) override;
    };

    //// Implementation

    template<class Descendant>
    template<class... Args>
    TracingEchoOnStreamsDescendant<Descendant>::TracingEchoOnStreamsDescendant(services::MethodSerializerFactory& serializerFactory, const EchoErrorPolicy& errorPolicy, services::Tracer& tracer, Args&&... args)
        : detail::TracingEchoOnStreamsDescendantHelperHolder(tracer)
        , Descendant(std::forward<Args>(args)..., serializerFactory, errorPolicy)
    {}

    template<class Descendant>
    template<class... Args>
    TracingEchoOnStreamsDescendant<Descendant>::TracingEchoOnStreamsDescendant(services::MethodSerializerFactory& redSerializerFactory, services::MethodSerializerFactory& blueSerializerFactory, const services::EchoChannelRouting& routing, const EchoErrorPolicy& errorPolicy, services::Tracer& tracer, Args&&... args)
        : detail::TracingEchoOnStreamsDescendantHelperHolder(tracer)
        , Descendant(std::forward<Args>(args)..., redSerializerFactory, blueSerializerFactory, routing, errorPolicy)
    {}

    template<class Descendant>
    void TracingEchoOnStreamsDescendant<Descendant>::Reset()
    {
        Descendant::Reset();
        detail::TracingEchoOnStreamsDescendantHelperHolder::Reset();
    }

    template<class Descendant>
    void TracingEchoOnStreamsDescendant<Descendant>::AddServiceTracer(ServiceTracer& service)
    {
        detail::TracingEchoOnStreamsDescendantHelperHolder::AddServiceTracer(service);
    }

    template<class Descendant>
    void TracingEchoOnStreamsDescendant<Descendant>::RemoveServiceTracer(const ServiceTracer& service)
    {
        detail::TracingEchoOnStreamsDescendantHelperHolder::RemoveServiceTracer(service);
    }

    template<class Descendant>
    infra::SharedPtr<MethodSerializer> TracingEchoOnStreamsDescendant<Descendant>::GrantSend(services::ServiceProxy& proxy)
    {
        return detail::TracingEchoOnStreamsDescendantHelperHolder::For(proxy.Channel()).GrantSend(Descendant::EchoOnStreams::GrantSend(proxy));
    }

    template<class Descendant>
    infra::SharedPtr<MethodDeserializer> TracingEchoOnStreamsDescendant<Descendant>::StartingMethod(EchoChannel channel, uint32_t serviceId, uint32_t methodId, infra::SharedPtr<MethodDeserializer>&& deserializer)
    {
        return detail::TracingEchoOnStreamsDescendantHelperHolder::For(channel).StartingMethod(serviceId, methodId, std::move(deserializer));
    }

    template<class Descendant>
    void TracingEchoOnStreamsDescendant<Descendant>::ReleaseDeserializer(EchoChannel channel)
    {
        Descendant::EchoOnStreams::ReleaseDeserializer(channel);
        detail::TracingEchoOnStreamsDescendantHelperHolder::For(channel).ReleaseDeserializer();
    }
}

#endif
