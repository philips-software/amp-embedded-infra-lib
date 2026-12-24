#ifndef SERVICES_TRACING_GATT_SERVER_NIMBLE_HPP
#define SERVICES_TRACING_GATT_SERVER_NIMBLE_HPP

#include "services/nimble/GattServerNimble.hpp"
#include "services/tracer/Tracer.hpp"

namespace services
{
    class TracingGattServerNimble
        : public services::GattServerNimble
    {
    public:
        template<std::size_t MaxServices, std::size_t MaxCharacteristicsPerService, std::size_t CharacteristicValueStorageSize, std::size_t MaxGattMessages>
        using WithMaxServicesCharacteristicsAndValueStorage =
            infra::WithStorage<
                infra::WithStorage<
                    infra::WithStorage<
                        infra::WithStorage<
                            infra::WithStorage<
                                // Storage for services and characteristics is duplicated to account for null terminators
                                TracingGattServerNimble, infra::BoundedVector<struct ble_gatt_svc_def>::WithMaxSize<MaxServices * 2>>,
                            infra::BoundedVector<struct ble_gatt_chr_def>::WithMaxSize<MaxCharacteristicsPerService*(MaxServices * 2)>>,
                        services::AttributeStorage::WithStorage<MaxCharacteristicsPerService * MaxServices, CharacteristicValueStorageSize>>,
                    infra::BoundedVector<ble_uuid_any_t>::WithMaxSize<MaxCharacteristicsPerService + MaxServices>>,
                GattDataQueue<MaxGattMessages>>;

        TracingGattServerNimble(
            infra::BoundedVector<struct ble_gatt_svc_def>& serviceDefinitionsStorage,
            infra::BoundedVector<struct ble_gatt_chr_def>& characteristicDefinitionsStorage,
            services::AttributeStorage& attributeStorage,
            infra::BoundedVector<ble_uuid_any_t>& uuidStorage,
            infra::BoundedDeque<GattMessageWithCharacteristic>& gattDataQueue,
            services::GapPeripheralNimble& gapPeripheral,
            services::Tracer& tracer);

        void AddService(services::GattServerService& service) override;
        UpdateStatus Update(const services::GattServerCharacteristicOperationsObserver& characteristic, infra::ConstByteRange data) override;

    protected:
        void OnCharacteristicRegistered(services::GattServerCharacteristic& characteristic) override;
        void OnAttributeModified(services::AttAttribute::Handle handle, infra::ConstByteRange& data) override;

    private:
        services::Tracer& tracer;
    };
}

#endif
