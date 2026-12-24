#include "services/nimble/GattServerNimble.hpp"
#include "host/ble_hs.h"
#include "host/ble_uuid.h"
#include "infra/event/EventDispatcher.hpp"
#include "infra/util/EnumCast.hpp"
#include "infra/util/Function.hpp"
#include "infra/util/LogAndAbort.hpp"
#include "infra/util/ReallyAssert.hpp"
#include "services/gatt/ble_svc_gatt.h"
#include "services/nimble/GapNimbleUtilities.hpp"
#include "services/nimble/LockGuard.hpp"
#include <optional>

namespace
{
    static infra::Function<int(uint16_t conn_handle, uint16_t attr_handle,
        struct ble_gatt_access_ctxt* ctxt, void* arg)>
        bleGattAccessCallback;

    static int BleGattAccessCallbackWrapper(uint16_t conn_handle, uint16_t attr_handle,
        struct ble_gatt_access_ctxt* ctxt, void* arg)
    {
        if (bleGattAccessCallback)
            return bleGattAccessCallback(conn_handle, attr_handle, ctxt, arg);
        return BLE_ATT_ERR_UNLIKELY;
    }

    ble_gatt_chr_flags ConvertProperties(services::GattCharacteristic::PropertyFlags properties)
    {
        really_assert(!infra::enum_cast(properties & services::GattCharacteristic::PropertyFlags::extended));
        return static_cast<ble_gatt_chr_flags>(infra::enum_cast(properties));
    }

    ble_gatt_chr_flags ConvertPermissions(services::GattServerCharacteristic::PermissionFlags permissions)
    {
        using PermissionFlags = services::GattServerCharacteristic::PermissionFlags;

        ble_gatt_chr_flags blePermissionFlags = 0;

        if ((permissions & PermissionFlags::authenticatedRead) != PermissionFlags::none)
            blePermissionFlags |= BLE_GATT_CHR_F_READ_AUTHEN;

        if ((permissions & PermissionFlags::authenticatedWrite) != PermissionFlags::none)
            blePermissionFlags |= BLE_GATT_CHR_F_WRITE_AUTHEN;

        if ((permissions & PermissionFlags::authorizedRead) != PermissionFlags::none)
            blePermissionFlags |= BLE_GATT_CHR_F_READ_AUTHOR;

        if ((permissions & PermissionFlags::authorizedWrite) != PermissionFlags::none)
            blePermissionFlags |= BLE_GATT_CHR_F_WRITE_AUTHOR;

        if ((permissions & PermissionFlags::encryptedRead) != PermissionFlags::none)
            blePermissionFlags |= BLE_GATT_CHR_F_READ_ENC;

        if ((permissions & PermissionFlags::encryptedWrite) != PermissionFlags::none)
            blePermissionFlags |= BLE_GATT_CHR_F_WRITE_ENC;

        return blePermissionFlags;
    }

}

namespace services
{

    GattServerNimble::GattServerNimble(
        infra::BoundedVector<struct ble_gatt_svc_def>& serviceDefinitionsStorage,
        infra::BoundedVector<struct ble_gatt_chr_def>& characteristicDefinitionsStorage,
        services::AttributeStorage& attributeStorage,
        infra::BoundedVector<ble_uuid_any_t>& uuidStorage,
        infra::BoundedDeque<GattMessageWithCharacteristic>& gattDataQueue,
        services::GapPeripheralNimble& gapPeripheral)
        : services::GapEventSink(static_cast<services::GapEventSource&>(gapPeripheral))
        , serviceDefinitionsStorage{ serviceDefinitionsStorage }
        , characteristicDefinitionsStorage{ characteristicDefinitionsStorage }
        , attributeStorage{ attributeStorage }
        , uuidStorage{ uuidStorage }
        , gattDataQueue{ gattDataQueue }
        , gapPeripheral{ gapPeripheral }
        , gattDataQueueMutex(xSemaphoreCreateMutexStatic(&gattDataQueueMutexStorage))
        , attributeStorageMutex(xSemaphoreCreateMutexStatic(&attributeStorageMutexStorage))
    {
        really_assert(services::GapEventSink::Attached());
        really_assert(gattDataQueueMutex != NULL);
        really_assert(attributeStorageMutex != NULL);

        ble_hs_cfg.gatts_register_cb = BleGattsRegisterCallback;
        ble_hs_cfg.gatts_register_arg = this;

        bleGattAccessCallback = [this](auto conn_handle, auto attr_handle, auto* ctxt, auto* arg)
        {
            return BleGattAccessCallback(conn_handle, attr_handle, ctxt, arg);
        };
    }

    GattServerNimble::~GattServerNimble()
    {
        vSemaphoreDelete(gattDataQueueMutex);
        vSemaphoreDelete(attributeStorageMutex);
    }

    // Services may never be deconstructed!
    void GattServerNimble::AddService(services::GattServerService& service)
    {
        serviceDefinitionsStorage.emplace_back();
        auto& serviceStorage = serviceDefinitionsStorage.back();
        serviceStorage.type = BLE_GATT_SVC_TYPE_PRIMARY;
        serviceStorage.uuid = AllocateUuid(service.Type());
        serviceStorage.characteristics = AddCharacteristics(service);
        serviceStorage.includes = nullptr;

        serviceDefinitionsStorage.emplace_back();
        auto& nullTerminator = serviceDefinitionsStorage.back();
        nullTerminator.type = BLE_GATT_SVC_TYPE_END;

        int ret = 0;
        ret = ble_gatts_count_cfg(&serviceStorage);
        really_assert_with_msg(ret == 0, "Unexpected return: %d", ret);
        ret = ble_gatts_add_svcs(&serviceStorage);
        really_assert_with_msg(ret == 0, "Unexpected return: %d", ret);
    }

    services::GattServerCharacteristicOperations::UpdateStatus GattServerNimble::Update(
        const services::GattServerCharacteristicOperationsObserver& characteristic, infra::ConstByteRange data)
    {
        struct os_mbuf* om;
        om = ble_hs_mbuf_from_flat(data.begin(), data.size());
        if (om == nullptr)
            return services::GattServerCharacteristicOperations::UpdateStatus::retry;

        // Note: A notification is always sent regardless of the peer-CCCD pair, meaning a notification will be sent
        // even if the peer is not subscribed or requested indications. This is because of two limitations:
        //  - It is not possible to read the peer-CCCD pair with the current NimBLE API.
        //  - The alternative `ble_gatts_chr_updated` does decode the peer-CCCD internally. Before another
        //    update on this characteristic is allowed it could wait for `BLE_GAP_EVENT_NOTIFY_TX` event.
        //    However, if the peer is not subscribed, the event will _never_ be triggered and the
        //    value will never be updatable again.
        // Sending a notification regardless of the peer-CCCD pair ensures the value is always updated,
        // and the peer will receive the update if subscribed.
        int ret = ble_gatts_notify_custom(gapPeripheral.GetConnectionHandle(), characteristic.CharacteristicValueHandle(), om);
        really_assert_with_msg(ret != BLE_HS_EAPP &&
                                   ret != BLE_HS_ENOTSUP &&
                                   ret != BLE_HS_EINVAL &&
                                   ret != BLE_ATT_ERR_INVALID_HANDLE,
            "Unexpected return: %d", ret); // Some errors should never happen
        if (ret != 0)
            return services::GattServerCharacteristicOperations::UpdateStatus::retry;

        // Technically the function `ble_gatts_chr_updated` should be called to marked the
        // characteristic value as updated, which will trigger a notification if the peer is subscribed.
        // However, the current use case only relies on notifications. Reads are not enabled.
        // Not calling this function solves an issue double notifications might be sent.
        //
        // For this same reason we don't update the value in the attribute storage.

        return services::GattServerCharacteristicOperations::UpdateStatus::success;
    }

    void GattServerNimble::OnGapEvent(ble_gap_event& event)
    {
        switch (event.type)
        {
            case BLE_GAP_EVENT_MTU:
                infra::EventDispatcher::Instance().Schedule([this, newMtu = event.mtu.value]()
                    {
                        SetAttMtu(newMtu);
                    });
                break;
        }
    }

    ble_gatt_chr_def* GattServerNimble::AddCharacteristics(services::GattServerService& service)
    {
        ble_gatt_chr_def* firstCharacteristic = nullptr;

        for (auto& characteristic : service.Characteristics())
        {
            characteristicDefinitionsStorage.emplace_back();
            auto& characteristicStorage = characteristicDefinitionsStorage.back();

            if (firstCharacteristic == nullptr)
                firstCharacteristic = &characteristicStorage;

            really_assert(
                (characteristic.Properties() & services::GattCharacteristic::PropertyFlags::indicate) ==
                services::GattCharacteristic::PropertyFlags::none); // See comment in ::Update

            characteristicStorage.uuid = AllocateUuid(characteristic.Type());
            characteristicStorage.access_cb = BleGattAccessCallbackWrapper;
            characteristicStorage.arg = &characteristic;
            characteristicStorage.descriptors = nullptr;
            characteristicStorage.flags = ConvertProperties(characteristic.Properties());
            characteristicStorage.flags |= ConvertPermissions(characteristic.Permissions());
#ifdef BLE_GATT_CHR_F_NOTIFY_INDICATE_ENC
            if ((characteristic.Permissions() & services::GattServerCharacteristic::PermissionFlags::encryptedWrite) != services::GattServerCharacteristic::PermissionFlags::none)
                characteristicStorage.flags |= BLE_GATT_CHR_F_NOTIFY_INDICATE_ENC;
#endif
            characteristicStorage.min_key_size = 0;
            characteristicStorage.val_handle = &characteristic.ValueHandle();

            really_assert(characteristic.Descriptors().empty());

            characteristic.Attach(*this);
        }

        characteristicDefinitionsStorage.emplace_back();
        auto& nullTerminator = characteristicDefinitionsStorage.back();
        nullTerminator.uuid = nullptr;

        return firstCharacteristic;
    }

    ble_uuid_t* GattServerNimble::AllocateUuid(const services::AttAttribute::Uuid& uuid)
    {
        uuidStorage.emplace_back();
        auto& storage = uuidStorage.back();

        storage = ToNimbleUuid(uuid);

        return reinterpret_cast<ble_uuid_t*>(&storage);
    }

    void GattServerNimble::BleGattsRegisterCallback(struct ble_gatt_register_ctxt* ctxt, void* arg)
    {
        auto* instance = reinterpret_cast<GattServerNimble*>(arg);

        switch (ctxt->op)
        {
            case BLE_GATT_REGISTER_OP_SVC:
                break;

            case BLE_GATT_REGISTER_OP_CHR:
            {
                if (ctxt->chr.chr_def->arg != nullptr) // If characteristic we care about
                {
                    auto* characteristic = reinterpret_cast<services::GattServerCharacteristic*>(ctxt->chr.chr_def->arg);
                    assert(characteristic->ValueHandle() != 0);
                    assert(&characteristic->ValueHandle() == ctxt->chr.chr_def->val_handle); // Ensure memory isn't garbage.
                    if (characteristic->ValueHandle() == 0 || &characteristic->ValueHandle() != ctxt->chr.chr_def->val_handle)
                        return;

                    {
                        LockGuard lock(instance->attributeStorageMutex);
                        instance->attributeStorage.Create(characteristic->ValueHandle(), characteristic->ValueLength());
                    }

                    characteristic->Handle() = characteristic->ValueHandle(); // Used for updates

                    instance->OnCharacteristicRegistered(*characteristic);

                    break;
                }
            }

            case BLE_GATT_REGISTER_OP_DSC:
                break;

            default:
                LOG_AND_ABORT_ENUM(ctxt->op);
        }
    }

    int GattServerNimble::BleGattAccessCallback(uint16_t conn_handle, uint16_t attr_handle,
        struct ble_gatt_access_ctxt* ctxt, void* arg)
    {
        switch (ctxt->op)
        {

            case BLE_GATT_ACCESS_OP_WRITE_CHR:
            {
                if (arg == nullptr)
                    break; // Not a characteristic we care about
                assert(arg == ctxt->chr->arg);
                auto* characteristic = reinterpret_cast<services::GattServerCharacteristic*>(arg);

                LockGuard lock(gattDataQueueMutex);

                assert(&characteristic->ValueHandle() == ctxt->chr->val_handle); // Make sure pointer is correct
                if (ctxt->chr->val_handle != &characteristic->ValueHandle())
                    return BLE_ATT_ERR_UNLIKELY;

                auto sizeToCopy = std::min(characteristic->ValueLength(), ctxt->om->om_len);
                auto data = infra::ConstByteRange(ctxt->om->om_data, ctxt->om->om_data + sizeToCopy);

                if (gattDataQueue.full())
                    return BLE_ATT_ERR_INSUFFICIENT_RES;

                {
                    LockGuard storageLock(attributeStorageMutex);
                    if (!attributeStorage.Write(characteristic->ValueHandle(), data))
                        return BLE_ATT_ERR_UNLIKELY;
                }

                OnAttributeModified(characteristic->ValueHandle(), data);
                NotifyCharacteristicObservers(*characteristic, data);

                break;
            }

            case BLE_GATT_ACCESS_OP_READ_CHR:
            {
                if (arg == nullptr)
                    break; // Not a characteristic we care about
                assert(arg == ctxt->chr->arg);
                auto* characteristic = reinterpret_cast<services::GattServerCharacteristic*>(arg);
                assert(&characteristic->ValueHandle() == ctxt->chr->val_handle); // Make sure pointer is correct
                if (ctxt->chr->val_handle != &characteristic->ValueHandle())
                    return BLE_ATT_ERR_UNLIKELY;

                LockGuard lock(attributeStorageMutex);

                auto data = attributeStorage.Read(characteristic->ValueHandle());
                if (!data.has_value())
                    return BLE_ATT_ERR_UNLIKELY;

                if (os_mbuf_append(ctxt->om, data->begin(), data->size()) != 0)
                    return BLE_ATT_ERR_INSUFFICIENT_RES;

                break;
            }

            case BLE_GATT_ACCESS_OP_WRITE_DSC:
            case BLE_GATT_ACCESS_OP_READ_DSC:
                return BLE_ATT_ERR_REQ_NOT_SUPPORTED;

            default:
                break;
        }

        return 0;
    }

    void GattServerNimble::NotifyCharacteristicObservers(services::GattServerCharacteristic& characteristic, infra::ConstByteRange data)
    {
        // Called from the nimble-thread with gattDataQueueMutex held

        gattDataQueue.emplace_back(&characteristic, data);

        infra::EventDispatcher::Instance().Schedule([this]()
            {
                while (true)
                {
                    std::optional<GattMessageWithCharacteristic> message;

                    {
                        LockGuard lock(gattDataQueueMutex);
                        if (gattDataQueue.empty())
                            break;

                        message.emplace(gattDataQueue.front());
                        gattDataQueue.pop_front();
                    }

                    const auto& [characteristic, data] = *message;
                    characteristic->NotifyObservers([&data = data](auto& observer)
                        {
                            observer.DataReceived(infra::MakeRange(data));
                        });
                }
            });
    }
}
