#ifndef SERVICES_GATT_SERVER_NIMBLE_HPP
#define SERVICES_GATT_SERVER_NIMBLE_HPP

#include "host/ble_gatt.h"
#include "infra/util/BoundedDeque.hpp"
#include "infra/util/BoundedVector.hpp"
#include "services/ble/Att.hpp"
#include "services/ble/GattServer.hpp"
#include "services/nimble/AttributeStorage.hpp"
#include "services/nimble/GapEventObserver.hpp"
#include "services/nimble/GapPeripheralNimble.hpp"

// clang-format off
#include <FreeRTOS.h>
#include "semphr.h"
// clang-format on

namespace services
{
    class GattServerNimble
        : public services::GattServer
        , public services::GattServerCharacteristicOperations
        , public services::AttMtuExchangeImpl
        , public GapEventSink
    {
    public:
        constexpr static std::size_t maxGattMessageLength = 256;
        using GattMessageBuffer = infra::BoundedVector<uint8_t>::WithMaxSize<maxGattMessageLength>;
        using GattMessageWithCharacteristic = std::pair<services::GattServerCharacteristic*, const GattMessageBuffer>;
        template<std::size_t MaxGattMessages>
        using GattDataQueue = infra::BoundedDeque<GattMessageWithCharacteristic>::WithMaxSize<MaxGattMessages>;

        template<std::size_t MaxServices, std::size_t MaxCharacteristicsPerService, std::size_t CharacteristicValueStorageSize, std::size_t MaxGattMessages>
        using WithMaxServicesCharacteristicsAndValueStorage =
            infra::WithStorage<
                infra::WithStorage<
                    infra::WithStorage<
                        infra::WithStorage<
                            infra::WithStorage<
                                // Storage for services and characteristics is duplicated to account for null terminators
                                GattServerNimble, infra::BoundedVector<struct ble_gatt_svc_def>::WithMaxSize<MaxServices * 2>>,
                            infra::BoundedVector<struct ble_gatt_chr_def>::WithMaxSize<MaxCharacteristicsPerService*(MaxServices * 2)>>,
                        services::AttributeStorage::WithStorage<MaxCharacteristicsPerService * MaxServices, CharacteristicValueStorageSize>>,
                    infra::BoundedVector<ble_uuid_any_t>::WithMaxSize<MaxCharacteristicsPerService + MaxServices>>,
                GattDataQueue<MaxGattMessages>>;

        GattServerNimble(
            infra::BoundedVector<struct ble_gatt_svc_def>& serviceDefinitionsStorage,
            infra::BoundedVector<struct ble_gatt_chr_def>& characteristicDefinitionsStorage,
            services::AttributeStorage& attributeStorage,
            infra::BoundedVector<ble_uuid_any_t>& uuidStorage,
            infra::BoundedDeque<GattMessageWithCharacteristic>& gattDataQueue,
            services::GapPeripheralNimble& gapPeripheral);
        ~GattServerNimble();

        // Implementation of services::GattServer
        void AddService(services::GattServerService& service) override;

        // Implementation of services::GattServerCharacteristicOperations
        UpdateStatus Update(const services::GattServerCharacteristicOperationsObserver& characteristic, infra::ConstByteRange data) override;

        // Implementation of GapEventSink
        void OnGapEvent(ble_gap_event& event) override;

    protected:
        virtual void OnCharacteristicRegistered(services::GattServerCharacteristic& characteristic) {};
        virtual void OnAttributeModified(services::AttAttribute::Handle handle, infra::ConstByteRange& data) {};

    private:
        ble_gatt_chr_def* AddCharacteristics(services::GattServerService& service);
        ble_uuid_t* AllocateUuid(const services::AttAttribute::Uuid& uuid);

        static void BleGattsRegisterCallback(struct ble_gatt_register_ctxt* ctxt, void* arg);
        int BleGattAccessCallback(uint16_t conn_handle, uint16_t attr_handle, struct ble_gatt_access_ctxt* ctxt, void* arg);
        void NotifyCharacteristicObservers(services::GattServerCharacteristic& characteristic, infra::ConstByteRange data);

    private:
        infra::BoundedVector<struct ble_gatt_svc_def>& serviceDefinitionsStorage;
        infra::BoundedVector<struct ble_gatt_chr_def>& characteristicDefinitionsStorage;
        services::AttributeStorage& attributeStorage;
        infra::BoundedVector<ble_uuid_any_t>& uuidStorage;
        infra::BoundedDeque<GattMessageWithCharacteristic>& gattDataQueue;

        services::GapPeripheralNimble& gapPeripheral;

        StaticSemaphore_t gattDataQueueMutexStorage{};
        SemaphoreHandle_t gattDataQueueMutex;
        StaticSemaphore_t attributeStorageMutexStorage{};
        SemaphoreHandle_t attributeStorageMutex;
    };
}

#endif // SERVICES_GATT_SERVER_NIMBLE_HPP
