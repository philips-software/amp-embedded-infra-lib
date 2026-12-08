#include "services/nimble/TracingGattServerNimble.hpp"

namespace services
{
    TracingGattServerNimble::TracingGattServerNimble(
        infra::BoundedVector<struct ble_gatt_svc_def>& serviceDefinitionsStorage,
        infra::BoundedVector<struct ble_gatt_chr_def>& characteristicDefinitionsStorage,
        services::AttributeStorage& attributeStorage,
        infra::BoundedVector<ble_uuid_any_t>& uuidStorage,
        infra::BoundedDeque<GattMessageWithCharacteristic>& gattDataQueue,
        services::GapPeripheralNimble& gapPeripheral,
        services::Tracer& tracer)
        : GattServerNimble{ serviceDefinitionsStorage, characteristicDefinitionsStorage, attributeStorage, uuidStorage, gattDataQueue, gapPeripheral }
        , tracer(tracer)
    {
        tracer.Trace() << "GattServer::GattServer()";
    }

    void TracingGattServerNimble::AddService(services::GattServerService& service)
    {
        GattServerNimble::AddService(service);
        tracer.Trace() << "GattServer::AddService " << service.Type();
    }

    services::GattServerCharacteristicOperations::UpdateStatus TracingGattServerNimble::Update(const services::GattServerCharacteristicOperationsObserver& characteristic, infra::ConstByteRange data)
    {
        auto result = GattServerNimble::Update(characteristic, data);
        tracer.Trace() << "GattServer::Update [" << characteristic.CharacteristicHandle() << "] 0x" << infra::AsHex(data) << " [" << static_cast<int>(result) << "]";
        return result;
    }

    void TracingGattServerNimble::OnCharacteristicRegistered(services::GattServerCharacteristic& characteristic)
    {
        tracer.Trace() << "GattServer::CharacteristicRegistered [" << characteristic.Handle() << "] " << characteristic.Type();
    }

    void TracingGattServerNimble::OnAttributeModified(services::AttAttribute::Handle handle, infra::ConstByteRange& data)
    {
        tracer.Trace() << "GattServer::AttributeModified [" << handle << "] L:" << data.size() << " 0x" << infra::AsHex(data);
    }
}
