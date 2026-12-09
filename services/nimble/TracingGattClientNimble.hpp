#ifndef SERVICES_TRACING_GATT_CLIENT_NIMBLE_HPP
#define SERVICES_TRACING_GATT_CLIENT_NIMBLE_HPP

#include "services/nimble/GattClientNimble.hpp"
#include "services/tracer/Tracer.hpp"

namespace services
{
    class TracingGattClientNimble
        : public GattClientNimble
    {
    public:
        explicit TracingGattClientNimble(GapEventSource& gapEventSource, services::Tracer& tracer);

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
        void HandleGapConnectEvent(const ble_gap_event& event) override;
        void HandleGapDisconnectEvent(const ble_gap_event& event) override;
        void HandleNotifyRxEvent(const ble_gap_event& event) override;
        int HandleServiceDiscoveryEvent(uint16_t connectionHandle, const struct ble_gatt_error* error, const struct ble_gatt_svc* service) override;
        int HandleCharacteristicDiscoveryEvent(uint16_t connectionHandle, const struct ble_gatt_error* error, const struct ble_gatt_chr* characteristic) override;
        int HandleDescriptorDiscoveryEvent(uint16_t connectionHandle, const struct ble_gatt_error* error, uint16_t characteristicValueHandle, const struct ble_gatt_dsc* descriptor) override;
        int HandleAttributeOperationCompleteEvent(uint16_t connectionHandle, const struct ble_gatt_error* error, struct ble_gatt_attr* attribute) override;
        int HandleMtuExchangeEvent(uint16_t connectionHandle, const struct ble_gatt_error* error, uint16_t mtu) override;

    private:
        services::Tracer& tracer;
    };
}

#endif
