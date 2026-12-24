#include "services/nimble/TracingGattClientNimble.hpp"
#include "host/ble_hs.h"

namespace
{
    const char* AttErrorToString(int status)
    {
        switch (status - BLE_HS_ERR_ATT_BASE)
        {
            case BLE_ATT_ERR_INVALID_HANDLE:
                return "INVALID_HANDLE";
            case BLE_ATT_ERR_READ_NOT_PERMITTED:
                return "READ_NOT_PERMITTED";
            case BLE_ATT_ERR_WRITE_NOT_PERMITTED:
                return "WRITE_NOT_PERMITTED";
            case BLE_ATT_ERR_INVALID_PDU:
                return "INVALID_PDU";
            case BLE_ATT_ERR_INSUFFICIENT_AUTHEN:
                return "INSUFFICIENT_AUTHEN";
            case BLE_ATT_ERR_REQ_NOT_SUPPORTED:
                return "REQ_NOT_SUPPORTED";
            case BLE_ATT_ERR_INVALID_OFFSET:
                return "INVALID_OFFSET";
            case BLE_ATT_ERR_INSUFFICIENT_AUTHOR:
                return "INSUFFICIENT_AUTHOR";
            case BLE_ATT_ERR_PREPARE_QUEUE_FULL:
                return "PREPARE_QUEUE_FULL";
            case BLE_ATT_ERR_ATTR_NOT_FOUND:
                return "ATTR_NOT_FOUND";
            case BLE_ATT_ERR_ATTR_NOT_LONG:
                return "ATTR_NOT_LONG";
            case BLE_ATT_ERR_INSUFFICIENT_KEY_SZ:
                return "INSUFFICIENT_KEY_SZ";
            case BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN:
                return "INVALID_ATTR_VALUE_LEN";
            case BLE_ATT_ERR_UNLIKELY:
                return "UNLIKELY";
            case BLE_ATT_ERR_INSUFFICIENT_ENC:
                return "INSUFFICIENT_ENC";
            case BLE_ATT_ERR_UNSUPPORTED_GROUP:
                return "UNSUPPORTED_GROUP";
            case BLE_ATT_ERR_INSUFFICIENT_RES:
                return "INSUFFICIENT_RES";
            case BLE_ATT_ERR_VALUE_NOT_ALLOWED:
                return "VALUE_NOT_ALLOWED";
            default:
                return nullptr;
        }
    }
}

namespace services
{
    TracingGattClientNimble::TracingGattClientNimble(GapEventSource& gapEventSource, services::Tracer& tracer)
        : GattClientNimble(gapEventSource)
        , tracer(tracer)
    {
        tracer.Trace() << "GattClient::GattClient()";
    }

    void TracingGattClientNimble::StartServiceDiscovery()
    {
        tracer.Trace() << "GattClient::StartServiceDiscovery";
        GattClientNimble::StartServiceDiscovery();
    }

    void TracingGattClientNimble::StartCharacteristicDiscovery(services::AttAttribute::Handle handle, services::AttAttribute::Handle endHandle)
    {
        tracer.Trace() << "GattClient::StartCharacteristicDiscovery";
        GattClientNimble::StartCharacteristicDiscovery(handle, endHandle);
    }

    void TracingGattClientNimble::StartDescriptorDiscovery(services::AttAttribute::Handle handle, services::AttAttribute::Handle endHandle)
    {
        tracer.Trace() << "GattClient::StartDescriptorDiscovery";
        GattClientNimble::StartDescriptorDiscovery(handle, endHandle);
    }

    void TracingGattClientNimble::ReadCharacteristic(services::AttAttribute::Handle handle, const infra::Function<void(const infra::ConstByteRange&)>& onResponse, const infra::Function<void(services::OperationStatus)>& onDone)
    {
        tracer.Trace() << "GattClient::ReadCharacteristic, Value Handle: " << handle;
        GattClientNimble::ReadCharacteristic(handle, onResponse, onDone);
    }

    void TracingGattClientNimble::WriteCharacteristic(services::AttAttribute::Handle handle, infra::ConstByteRange data, const infra::Function<void(services::OperationStatus)>& onDone)
    {
        tracer.Trace() << "GattClient::WriteCharacteristic, Value Handle: " << handle << ", data: " << infra::AsHex(data);
        GattClientNimble::WriteCharacteristic(handle, data, onDone);
    }

    void TracingGattClientNimble::WriteCharacteristicWithoutResponse(services::AttAttribute::Handle handle, infra::ConstByteRange data, const infra::Function<void(services::OperationStatus)>& onDone)
    {
        tracer.Trace() << "GattClient::WriteCharacteristicWithoutResponse, Value Handle: " << handle << ", data: " << infra::AsHex(data);
        GattClientNimble::WriteCharacteristicWithoutResponse(handle, data, onDone);
    }

    void TracingGattClientNimble::ReadDescriptor(services::AttAttribute::Handle handle, const infra::Function<void(const infra::ConstByteRange&)>& onResponse, const infra::Function<void(services::OperationStatus)>& onDone)
    {
        tracer.Trace() << "GattClient::ReadDescriptor, Value Handle: " << handle;
        GattClientNimble::ReadDescriptor(handle, onResponse, onDone);
    }

    void TracingGattClientNimble::WriteDescriptor(services::AttAttribute::Handle handle, infra::ConstByteRange data, const infra::Function<void(services::OperationStatus)>& onDone)
    {
        tracer.Trace() << "GattClient::WriteDescriptor, Handle: " << handle << ", data: " << infra::AsHex(data);
        GattClientNimble::WriteDescriptor(handle, data, onDone);
    }

    void TracingGattClientNimble::MtuExchange(const infra::Function<void(services::OperationStatus)>& onDone)
    {
        tracer.Trace() << "GattClient::MtuExchange";
        GattClientNimble::MtuExchange(onDone);
    }

    void TracingGattClientNimble::HandleGapConnectEvent(const ble_gap_event& event)
    {
        if (event.connect.status != 0)
            tracer.Trace() << "GattClient::HandleGapConnectEvent, status: 0x" << infra::hex << event.connect.status;
        else
            tracer.Trace() << "GattClient::HandleGapConnectEvent, status: 0, handle: " << event.connect.conn_handle;
        GattClientNimble::HandleGapConnectEvent(event);
    }

    void TracingGattClientNimble::HandleGapDisconnectEvent(const ble_gap_event& event)
    {
        tracer.Trace() << "GattClient::HandleGapDisconnectEvent, handle: " << event.disconnect.conn.conn_handle << ", reason: " << event.disconnect.reason;
        GattClientNimble::HandleGapDisconnectEvent(event);
    }

    void TracingGattClientNimble::HandleNotifyRxEvent(const ble_gap_event& event)
    {
        if (event.notify_rx.indication)
            tracer.Trace() << "GattClient::HandleNotifyRxEvent, indication, handle: " << event.notify_rx.attr_handle;
        else
            tracer.Trace() << "GattClient::HandleNotifyRxEvent, notification, handle: " << event.notify_rx.attr_handle;
        GattClientNimble::HandleNotifyRxEvent(event);
    }

    int TracingGattClientNimble::HandleServiceDiscoveryEvent(uint16_t connectionHandle, const struct ble_gatt_error* error, const struct ble_gatt_svc* service)
    {
        if (service != nullptr)
            tracer.Trace() << "GattClient::HandleServiceDiscoveryEvent, startHandle: " << service->start_handle << ", endHandle: " << service->end_handle;
        else
            tracer.Trace() << "GattClient::HandleServiceDiscoveryEvent " << (error->status == BLE_HS_EDONE ? "complete" : "error") << ", status: 0x" << infra::hex << error->status;

        return GattClientNimble::HandleServiceDiscoveryEvent(connectionHandle, error, service);
    }

    int TracingGattClientNimble::HandleCharacteristicDiscoveryEvent(uint16_t connectionHandle, const struct ble_gatt_error* error, const struct ble_gatt_chr* characteristic)
    {
        if (characteristic != nullptr)
            tracer.Trace() << "GattClient::HandleCharacteristicDiscoveryEvent, defHandle: " << characteristic->def_handle << ", valHandle: " << characteristic->val_handle;
        else
            tracer.Trace() << "GattClient::HandleCharacteristicDiscoveryEvent " << (error->status == BLE_HS_EDONE ? "complete" : "error") << ", status: 0x" << infra::hex << error->status;

        return GattClientNimble::HandleCharacteristicDiscoveryEvent(connectionHandle, error, characteristic);
    }

    int TracingGattClientNimble::HandleDescriptorDiscoveryEvent(uint16_t connectionHandle, const struct ble_gatt_error* error, uint16_t characteristicValueHandle, const struct ble_gatt_dsc* descriptor)
    {
        if (descriptor != nullptr)
            tracer.Trace() << "GattClient::HandleDescriptorDiscoveryEvent, handle: " << descriptor->handle;
        else
            tracer.Trace() << "GattClient::HandleDescriptorDiscoveryEvent " << (error->status == BLE_HS_EDONE ? "complete" : "error") << ", status: 0x" << infra::hex << error->status;

        return GattClientNimble::HandleDescriptorDiscoveryEvent(connectionHandle, error, characteristicValueHandle, descriptor);
    }

    int TracingGattClientNimble::HandleAttributeOperationCompleteEvent(uint16_t connectionHandle, const struct ble_gatt_error* error, struct ble_gatt_attr* attribute)
    {
        if (error->status == 0)
            tracer.Trace() << "GattClient::HandleAttributeOperationCompleteEvent, handle: " << attribute->handle;
        else
        {
            tracer.Trace() << "GattClient::HandleAttributeOperationCompleteEvent error, status: 0x" << infra::hex << error->status;
            if (const auto* errorStr = AttErrorToString(error->status))
                tracer.Continue() << " (" << errorStr << ")";
        }

        return GattClientNimble::HandleAttributeOperationCompleteEvent(connectionHandle, error, attribute);
    }

    int TracingGattClientNimble::HandleMtuExchangeEvent(uint16_t connectionHandle, const struct ble_gatt_error* error, uint16_t mtu)
    {
        if (error->status == 0)
            tracer.Trace() << "GattClient::HandleMtuExchangeEvent, mtu: " << mtu;
        else
            tracer.Trace() << "GattClient::HandleMtuExchangeEvent error, status: 0x" << infra::hex << error->status;
        return GattClientNimble::HandleMtuExchangeEvent(connectionHandle, error, mtu);
    }
}
