#ifndef SERVICES_GATT_CLIENT_NIMBLE_HPP
#define SERVICES_GATT_CLIENT_NIMBLE_HPP

#include "host/ble_gap.h"
#include "host/ble_gatt.h"
#include "infra/util/BoundedDeque.hpp"
#include "infra/util/Function.hpp"
#include "services/ble/Att.hpp"
#include "services/ble/Gatt.hpp"
#include "services/ble/GattClient.hpp"
#include "services/nimble/GapEventObserver.hpp"
#include <atomic>

// clang-format off
#include <FreeRTOS.h>
#include "semphr.h"
// clang-format on

namespace services
{
    class GattClientNimble
        : public services::GattClient
        , public services::AttMtuExchangeImpl
        , public GapEventSink
    {
    public:
        explicit GattClientNimble(GapEventSource& gapEventSource);
        ~GattClientNimble();

        // Implementation of services::GattClient
        void StartServiceDiscovery() override;
        void StartCharacteristicDiscovery(services::AttAttribute::Handle handle, services::AttAttribute::Handle endHandle) override;
        void StartDescriptorDiscovery(services::AttAttribute::Handle handle, services::AttAttribute::Handle endHandle) override;
        void ReadCharacteristic(services::AttAttribute::Handle handle, const infra::Function<void(const infra::ConstByteRange&)>& onResponse, const infra::Function<void(services::OperationStatus)>& onDone) override;
        void WriteCharacteristic(services::AttAttribute::Handle handle, infra::ConstByteRange data, const infra::Function<void(services::OperationStatus)>& onDone) override;
        void WriteCharacteristicWithoutResponse(services::AttAttribute::Handle handle, infra::ConstByteRange data, const infra::Function<void(services::OperationStatus)>& onDone) override;
        void ReadDescriptor(services::AttAttribute::Handle handle, const infra::Function<void(const infra::ConstByteRange&)>& onResponse, const infra::Function<void(services::OperationStatus)>& onDone) override;
        void WriteDescriptor(services::AttAttribute::Handle handle, infra::ConstByteRange data, const infra::Function<void(services::OperationStatus)>& onDone) override;
        void MtuExchange(const infra::Function<void(services::OperationStatus)>& onDone) override;

    protected:
        // Implementation of GapEventSink
        void OnGapEvent(ble_gap_event& event) override;

        virtual void HandleGapConnectEvent(const ble_gap_event& event);
        virtual void HandleGapDisconnectEvent(const ble_gap_event& event);
        virtual void HandleNotifyRxEvent(const ble_gap_event& event);
        virtual int HandleServiceDiscoveryEvent(uint16_t connectionHandle, const struct ble_gatt_error* error, const struct ble_gatt_svc* service);
        virtual int HandleCharacteristicDiscoveryEvent(uint16_t connectionHandle, const struct ble_gatt_error* error, const struct ble_gatt_chr* characteristic);
        virtual int HandleDescriptorDiscoveryEvent(uint16_t connectionHandle, const struct ble_gatt_error* error, uint16_t characteristicValueHandle, const struct ble_gatt_dsc* descriptor);
        virtual int HandleAttributeOperationCompleteEvent(uint16_t connectionHandle, const struct ble_gatt_error* error, struct ble_gatt_attr* attribute);
        virtual int HandleMtuExchangeEvent(uint16_t connectionHandle, const struct ble_gatt_error* error, uint16_t mtu);

    private:
        static int ServiceDiscoveryCallback(uint16_t connectionHandle, const struct ble_gatt_error* error, const struct ble_gatt_svc* service, void* arg);
        static int CharacteristicDiscoveryCallback(uint16_t connectionHandle, const struct ble_gatt_error* error, const struct ble_gatt_chr* characteristic, void* arg);
        static int DescriptorDiscoveryCallback(uint16_t connectionHandle, const struct ble_gatt_error* error, uint16_t characteristicValueHandle, const struct ble_gatt_dsc* descriptor, void* arg);
        static int AttributeOperationCallback(uint16_t connectionHandle, const struct ble_gatt_error* error, struct ble_gatt_attr* attribute, void* arg);
        static int MtuExchangeCallback(uint16_t connectionHandle, const struct ble_gatt_error* error, uint16_t mtu, void* arg);

    private:
        enum class DiscoveryKind : uint8_t
        {
            service,
            characteristic,
            descriptor
        };

        struct DiscoveryEvent
        {
            DiscoveryKind kind;
            uint16_t connectionHandle;
            uint16_t status;

            union
            {
                ble_gatt_svc service;
                ble_gatt_chr characteristic;
                ble_gatt_dsc descriptor;
            };
        };

        struct ReceivedNotification
        {
            os_mbuf* buffer;
            uint16_t connectionHandle;
            uint16_t handle;
            bool indication;
        };

        int QueueDiscoveryEvent(DiscoveryEvent event);
        void DeliverDiscoveryEvents();
        void NotifyDiscovered(const DiscoveryEvent& event);
        void NotifyDiscoveryComplete(DiscoveryKind kind, services::OperationStatus status);
        void DeliverNotifications();
        services::OperationStatus AttemptStartNotifyingOperation(const infra::Function<void(const infra::ConstByteRange&)>& onResponse, const infra::Function<void(services::OperationStatus)>& onDone);

        std::atomic<uint16_t> connectionHandle{ BLE_HS_CONN_HANDLE_NONE };

        infra::BoundedDeque<DiscoveryEvent>::WithMaxSize<32> discoveryEvents;
        bool discoveryEventDeliveryPending = false;
        StaticSemaphore_t discoveryEventsMutexStorage{};
        SemaphoreHandle_t discoveryEventsMutex;

        infra::BoundedDeque<ReceivedNotification>::WithMaxSize<16> receivedNotifications;
        bool notificationDeliveryPending = false;
        StaticSemaphore_t receivedNotificationsMutexStorage{};
        SemaphoreHandle_t receivedNotificationsMutex;

        uint16_t operationConnectionHandle = BLE_HS_CONN_HANDLE_NONE;
        os_mbuf* operationBuffer = nullptr;

        infra::AutoResetFunction<void(const infra::ConstByteRange&)> onReadResponse;
        infra::AutoResetFunction<void(services::OperationStatus), sizeof(void*) + sizeof(infra::Function<void(services::OperationStatus)>)> onOperationDone;
    };
}

#endif
