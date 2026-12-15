#include "services/nimble/GattClientNimble.hpp"
#include "host/ble_gap.h"
#include "host/ble_gatt.h"
#include "host/ble_hs.h"
#include "infra/event/EventDispatcher.hpp"
#include "infra/util/ByteRange.hpp"
#include "infra/util/Function.hpp"
#include "infra/util/LogAndAbort.hpp"
#include "infra/util/ReallyAssert.hpp"
#include "services/ble/Att.hpp"
#include "services/ble/Gatt.hpp"
#include "services/nimble/GapNimbleUtilities.hpp"
#include "services/nimble/LockGuard.hpp"
#include <algorithm>
#include <array>
#include <utility>

namespace
{
    services::AttAttribute::Uuid ToServicesAttUuid(const ble_uuid_any_t& bleUuid)
    {
        if (bleUuid.u.type == BLE_UUID_TYPE_16)
            return services::AttAttribute::Uuid16{ bleUuid.u16.value };
        else if (bleUuid.u.type == BLE_UUID_TYPE_128)
        {
            std::array<uint8_t, 16> uuid128;
            // Do a reverse copy because the Uuid128 constructor will swap the bytes again to convert to big-endian.
            std::reverse_copy(std::begin(bleUuid.u128.value), std::end(bleUuid.u128.value), uuid128.begin());
            return services::AttAttribute::Uuid128{ uuid128 };
        }
        else
            LOG_AND_ABORT("Unknown BLE UUID type %d", static_cast<int>(bleUuid.u.type));
    }

    bool IsSuccess(const ble_gatt_error* error)
    {
        return error->status == 0;
    }

    services::OperationStatus CallbackResultToOperationStatus(const ble_gatt_error* error)
    {
        return IsSuccess(error) ? services::OperationStatus::success : services::OperationStatus::error;
    }

    services::OperationStatus ErrorToOperationStatus(int status)
    {
        if (status == BLE_HS_ENOMEM)
            return services::OperationStatus::retry;

        return services::OperationStatus::error;
    }
}

namespace services
{
    GattClientNimble::GattClientNimble(GapEventSource& gapEventSource)
        : GapEventSink(gapEventSource)
        , discoveryEventsMutex(xSemaphoreCreateMutexStatic(&discoveryEventsMutexStorage))
        , receivedNotificationsMutex(xSemaphoreCreateMutexStatic(&receivedNotificationsMutexStorage))
    {
        really_assert(services::GapEventSink::Attached());
        really_assert(discoveryEventsMutex != NULL);
        really_assert(receivedNotificationsMutex != NULL);
        really_assert(ble_gattc_init() == 0);
    }

    GattClientNimble::~GattClientNimble()
    {
        vSemaphoreDelete(discoveryEventsMutex);
        vSemaphoreDelete(receivedNotificationsMutex);
    }

    void GattClientNimble::StartServiceDiscovery()
    {
        auto result = ble_gattc_disc_all_svcs(connectionHandle.load(), &ServiceDiscoveryCallback, this);
        if (result != 0)
            NotifyDiscoveryComplete(DiscoveryKind::service, ErrorToOperationStatus(result));
    }

    int GattClientNimble::ServiceDiscoveryCallback(uint16_t connectionHandle, const struct ble_gatt_error* error, const struct ble_gatt_svc* service, void* arg)
    {
        auto instance = static_cast<GattClientNimble*>(arg);
        return instance->HandleServiceDiscoveryEvent(connectionHandle, error, service);
    }

    int GattClientNimble::HandleServiceDiscoveryEvent(uint16_t connectionHandle, const struct ble_gatt_error* error, const struct ble_gatt_svc* service)
    {
        DiscoveryEvent event{ DiscoveryKind::service, connectionHandle, error->status };
        if (IsSuccess(error))
            event.service = *service;

        if (this->connectionHandle == BLE_HS_CONN_HANDLE_NONE)
        {
            event.status = BLE_HS_ENOTCONN;
            QueueDiscoveryEvent(event);
            return BLE_HS_EUNKNOWN;
        }
        assert(this->connectionHandle == connectionHandle);

        return QueueDiscoveryEvent(event);
    }

    void GattClientNimble::StartCharacteristicDiscovery(services::AttAttribute::Handle handle, services::AttAttribute::Handle endHandle)
    {
        auto result = ble_gattc_disc_all_chrs(connectionHandle.load(), handle, endHandle, &CharacteristicDiscoveryCallback, this);
        if (result != 0)
            NotifyDiscoveryComplete(DiscoveryKind::characteristic, ErrorToOperationStatus(result));
    }

    int GattClientNimble::CharacteristicDiscoveryCallback(uint16_t connectionHandle, const struct ble_gatt_error* error, const struct ble_gatt_chr* characteristic, void* arg)
    {
        auto instance = static_cast<GattClientNimble*>(arg);
        return instance->HandleCharacteristicDiscoveryEvent(connectionHandle, error, characteristic);
    }

    int GattClientNimble::HandleCharacteristicDiscoveryEvent(uint16_t connectionHandle, const struct ble_gatt_error* error, const struct ble_gatt_chr* characteristic)
    {
        DiscoveryEvent event{ DiscoveryKind::characteristic, connectionHandle, error->status };
        if (IsSuccess(error))
            event.characteristic = *characteristic;

        if (this->connectionHandle == BLE_HS_CONN_HANDLE_NONE)
        {
            event.status = BLE_HS_ENOTCONN;
            QueueDiscoveryEvent(event);
            return BLE_HS_EUNKNOWN;
        }
        assert(this->connectionHandle == connectionHandle);

        return QueueDiscoveryEvent(event);
    }

    void GattClientNimble::StartDescriptorDiscovery(services::AttAttribute::Handle handle, services::AttAttribute::Handle endHandle)
    {
        auto result = ble_gattc_disc_all_dscs(connectionHandle.load(), handle, endHandle, &DescriptorDiscoveryCallback, this);
        if (result != 0)
            NotifyDiscoveryComplete(DiscoveryKind::descriptor, ErrorToOperationStatus(result));
    }

    int GattClientNimble::DescriptorDiscoveryCallback(uint16_t connectionHandle, const struct ble_gatt_error* error, uint16_t characteristicValueHandle, const struct ble_gatt_dsc* descriptor, void* arg)
    {
        auto instance = static_cast<GattClientNimble*>(arg);
        return instance->HandleDescriptorDiscoveryEvent(connectionHandle, error, characteristicValueHandle, descriptor);
    }

    int GattClientNimble::HandleDescriptorDiscoveryEvent(uint16_t connectionHandle, const struct ble_gatt_error* error, uint16_t characteristicValueHandle, const struct ble_gatt_dsc* descriptor)
    {
        DiscoveryEvent event{ DiscoveryKind::descriptor, connectionHandle, error->status };
        if (IsSuccess(error))
            event.descriptor = *descriptor;

        if (this->connectionHandle == BLE_HS_CONN_HANDLE_NONE)
        {
            event.status = BLE_HS_ENOTCONN;
            QueueDiscoveryEvent(event);
            return BLE_HS_EUNKNOWN;
        }
        assert(this->connectionHandle == connectionHandle);

        return QueueDiscoveryEvent(event);
    }

    void GattClientNimble::ReadCharacteristic(services::AttAttribute::Handle handle, const infra::Function<void(const infra::ConstByteRange&)>& onResponse, const infra::Function<void(services::OperationStatus)>& onDone)
    {
        auto status = AttemptStartNotifyingOperation(onResponse, onDone);
        if (status != services::OperationStatus::success)
        {
            onDone(status);
            return;
        }

        auto result = ble_gattc_read(operationConnectionHandle, handle, &AttributeOperationCallback, this);
        if (result != 0)
        {
            onReadResponse = nullptr;
            onOperationDone(ErrorToOperationStatus(result));
        }
    }

    void GattClientNimble::WriteCharacteristic(services::AttAttribute::Handle handle, infra::ConstByteRange data, const infra::Function<void(services::OperationStatus)>& onDone)
    {
        auto status = AttemptStartNotifyingOperation(nullptr, onDone);
        if (status != services::OperationStatus::success)
        {
            onDone(status);
            return;
        }

        auto result = ble_gattc_write_flat(operationConnectionHandle, handle, data.begin(), data.size(), &AttributeOperationCallback, this);
        if (result != 0)
            onOperationDone(ErrorToOperationStatus(result));
    }

    void GattClientNimble::WriteCharacteristicWithoutResponse(services::AttAttribute::Handle handle, infra::ConstByteRange data, const infra::Function<void(services::OperationStatus)>& onDone)
    {
        auto result = ble_gattc_write_no_rsp_flat(connectionHandle.load(), handle, data.begin(), data.size());
        if (result == 0)
            onDone(services::OperationStatus::success);
        else
            onDone(ErrorToOperationStatus(result));
    }

    void GattClientNimble::ReadDescriptor(services::AttAttribute::Handle handle, const infra::Function<void(const infra::ConstByteRange&)>& onResponse, const infra::Function<void(services::OperationStatus)>& onDone)
    {
        auto status = AttemptStartNotifyingOperation(onResponse, onDone);
        if (status != services::OperationStatus::success)
        {
            onDone(status);
            return;
        }

        auto result = ble_gattc_read(operationConnectionHandle, handle, &AttributeOperationCallback, this);
        if (result != 0)
        {
            onReadResponse = nullptr;
            onOperationDone(ErrorToOperationStatus(result));
        }
    }

    void GattClientNimble::WriteDescriptor(services::AttAttribute::Handle handle, infra::ConstByteRange data, const infra::Function<void(services::OperationStatus)>& onDone)
    {
        auto status = AttemptStartNotifyingOperation(nullptr, onDone);
        if (status != services::OperationStatus::success)
        {
            onDone(status);
            return;
        }

        auto result = ble_gattc_write_flat(operationConnectionHandle, handle, data.begin(), data.size(), &AttributeOperationCallback, this);
        if (result != 0)
            onOperationDone(ErrorToOperationStatus(result));
    }

    int GattClientNimble::AttributeOperationCallback(uint16_t connectionHandle, const struct ble_gatt_error* error, struct ble_gatt_attr* attribute, void* arg)
    {
        auto instance = static_cast<GattClientNimble*>(arg);
        return instance->HandleAttributeOperationCompleteEvent(connectionHandle, error, attribute);
    }

    int GattClientNimble::HandleAttributeOperationCompleteEvent(uint16_t connectionHandle, const struct ble_gatt_error* error, struct ble_gatt_attr* attribute)
    {
        if (this->connectionHandle == BLE_HS_CONN_HANDLE_NONE)
        {
            infra::EventDispatcher::Instance().Schedule([this]()
                {
                    onReadResponse = nullptr;
                    onOperationDone(services::OperationStatus::error);
                });
            return BLE_HS_EUNKNOWN;
        }
        assert(this->connectionHandle == connectionHandle);

        really_assert(operationBuffer == nullptr);
        // Clearing om transfers ownership from NimBLE until main-thread delivery completes.
        operationBuffer = IsSuccess(error) && attribute != nullptr ? std::exchange(attribute->om, nullptr) : nullptr;
        infra::EventDispatcher::Instance().Schedule([this, connectionHandle, status = CallbackResultToOperationStatus(error)]() mutable
            {
                auto* buffer = std::exchange(operationBuffer, nullptr);
                auto onResponse = std::move(onReadResponse);
                auto onDone = std::move(onOperationDone);

                if (this->connectionHandle != connectionHandle)
                {
                    // Release the transferred read buffer when its connection is gone.
                    if (buffer != nullptr)
                        really_assert(os_mbuf_free_chain(buffer) == 0);
                    onDone(services::OperationStatus::error);
                    return;
                }

                if (status == services::OperationStatus::success && onResponse)
                {
                    really_assert(buffer != nullptr);
                    onResponse(ToByteRange(buffer, &buffer));
                }

                if (buffer != nullptr)
                    // ToByteRange updates buffer if pullup replaces the retained chain head.
                    really_assert(os_mbuf_free_chain(buffer) == 0);

                onDone(status);
            });

        return 0;
    }

    void GattClientNimble::OnGapEvent(ble_gap_event& event)
    {
        switch (event.type)
        {
            case BLE_GAP_EVENT_CONNECT:
                HandleGapConnectEvent(event);
                break;
            case BLE_GAP_EVENT_DISCONNECT:
                HandleGapDisconnectEvent(event);
                break;
            case BLE_GAP_EVENT_NOTIFY_RX:
                HandleNotifyRxEvent(event);
                break;
            default:
                break;
        }
    }

    void GattClientNimble::HandleGapConnectEvent(const ble_gap_event& event)
    {
        if (event.connect.status == 0)
        {
            auto handle = event.connect.conn_handle;
            if (IsMasterConnection(handle))
            {
                really_assert(connectionHandle == BLE_HS_CONN_HANDLE_NONE);
                connectionHandle = handle;
            }
        }
    }

    void GattClientNimble::HandleGapDisconnectEvent(const ble_gap_event& event)
    {
        auto handle = event.disconnect.conn.conn_handle;
        connectionHandle.compare_exchange_strong(handle, BLE_HS_CONN_HANDLE_NONE);
    }

    void GattClientNimble::HandleNotifyRxEvent(const ble_gap_event& event)
    {
        if (connectionHandle == BLE_HS_CONN_HANDLE_NONE || connectionHandle != event.notify_rx.conn_handle)
            return;

        auto* buffer = event.notify_rx.om;
        if (buffer == nullptr)
            return;

        LockGuard lock(receivedNotificationsMutex);

        if (receivedNotifications.full())
        {
            really_assert_with_msg(!event.notify_rx.indication, "Indication received but notification queue is full");
            return;
        }

        const_cast<ble_gap_event&>(event).notify_rx.om = nullptr; // Prevent NimBLE from freeing the mbuf
        receivedNotifications.push_back({ buffer, event.notify_rx.conn_handle, event.notify_rx.attr_handle, event.notify_rx.indication != 0 });

        if (!std::exchange(notificationDeliveryPending, true))
            infra::EventDispatcher::Instance().Schedule([this]()
                {
                    DeliverNotifications();
                });
    }

    int GattClientNimble::QueueDiscoveryEvent(DiscoveryEvent event)
    {
        LockGuard lock(discoveryEventsMutex);

        auto result = 0;

        // The last slot is kept for the completion; a non-zero return ends the NimBLE procedure without further callbacks
        if (event.status == 0 && discoveryEvents.size() >= discoveryEvents.max_size() - 1)
        {
            event.status = BLE_HS_ENOMEM;
            result = BLE_HS_ENOMEM;
        }

        discoveryEvents.push_back(event);

        if (!std::exchange(discoveryEventDeliveryPending, true))
            infra::EventDispatcher::Instance().Schedule([this]()
                {
                    DeliverDiscoveryEvents();
                });

        return result;
    }

    void GattClientNimble::DeliverDiscoveryEvents()
    {
        while (true)
        {
            DiscoveryEvent event;

            {
                LockGuard lock(discoveryEventsMutex);
                if (discoveryEvents.empty())
                {
                    discoveryEventDeliveryPending = false;
                    break;
                }

                event = discoveryEvents.front();
                discoveryEvents.pop_front();
            }

            const auto connected = connectionHandle == event.connectionHandle;

            if (event.status == 0)
            {
                if (connected)
                    NotifyDiscovered(event);
            }
            else
            {
                const auto operationStatus = connected && event.status == BLE_HS_EDONE ? services::OperationStatus::success : services::OperationStatus::error;
                NotifyDiscoveryComplete(event.kind, operationStatus);
            }
        }
    }

    void GattClientNimble::NotifyDiscovered(const DiscoveryEvent& event)
    {
        infra::Subject<services::GattClientObserver>::NotifyObservers([&event](auto& observer)
            {
                switch (event.kind)
                {
                    case DiscoveryKind::service:
                        observer.ServiceDiscovered(ToServicesAttUuid(event.service.uuid), event.service.start_handle, event.service.end_handle);
                        break;
                    case DiscoveryKind::characteristic:
                        observer.CharacteristicDiscovered(ToServicesAttUuid(event.characteristic.uuid), event.characteristic.def_handle, event.characteristic.val_handle, static_cast<services::GattCharacteristic::PropertyFlags>(event.characteristic.properties));
                        break;
                    case DiscoveryKind::descriptor:
                        observer.DescriptorDiscovered(ToServicesAttUuid(event.descriptor.uuid), event.descriptor.handle);
                        break;
                    default:
                        LOG_AND_ABORT_ENUM(event.kind);
                }
            });
    }

    void GattClientNimble::NotifyDiscoveryComplete(DiscoveryKind kind, services::OperationStatus status)
    {
        infra::Subject<services::GattClientObserver>::NotifyObservers([kind, status](auto& observer)
            {
                switch (kind)
                {
                    case DiscoveryKind::service:
                        observer.ServiceDiscoveryComplete(status);
                        break;
                    case DiscoveryKind::characteristic:
                        observer.CharacteristicDiscoveryComplete(status);
                        break;
                    case DiscoveryKind::descriptor:
                        observer.DescriptorDiscoveryComplete(status);
                        break;
                    default:
                        LOG_AND_ABORT_ENUM(kind);
                }
            });
    }

    void GattClientNimble::DeliverNotifications()
    {
        while (true)
        {
            ReceivedNotification notification;

            {
                LockGuard lock(receivedNotificationsMutex);
                if (receivedNotifications.empty())
                {
                    notificationDeliveryPending = false;
                    break;
                }

                notification = receivedNotifications.front();
                receivedNotifications.pop_front();
            }

            if (connectionHandle == notification.connectionHandle)
            {
                infra::ConstByteRange data = ToByteRange(notification.buffer, &notification.buffer);
                infra::Subject<services::GattClientObserver>::NotifyObservers([&notification, &data](auto& observer)
                    {
                        if (notification.indication)
                            observer.IndicationReceived(notification.handle, data, infra::emptyFunction);
                        else
                            observer.NotificationReceived(notification.handle, data);
                    });
            }

            really_assert(os_mbuf_free_chain(notification.buffer) == 0);
        }
    }

    services::OperationStatus GattClientNimble::AttemptStartNotifyingOperation(const infra::Function<void(const infra::ConstByteRange&)>& onResponse, const infra::Function<void(services::OperationStatus)>& onDone)
    {
        auto handle = connectionHandle.load();
        if (handle == BLE_HS_CONN_HANDLE_NONE)
            return services::OperationStatus::error;

        operationConnectionHandle = handle;
        onReadResponse = onResponse;
        onOperationDone = onDone;
        return services::OperationStatus::success;
    }

    void GattClientNimble::MtuExchange(const infra::Function<void(services::OperationStatus)>& onDone)
    {
        onOperationDone = onDone;
        auto result = ble_gattc_exchange_mtu(connectionHandle.load(), &MtuExchangeCallback, this);
        really_assert_with_msg(result != BLE_HS_EALREADY, "MTU already exchanged");
        if (result != 0)
            onOperationDone(ErrorToOperationStatus(result));
    }

    int GattClientNimble::MtuExchangeCallback(uint16_t connectionHandle, const struct ble_gatt_error* error, uint16_t mtu, void* arg)
    {
        auto instance = static_cast<GattClientNimble*>(arg);
        return instance->HandleMtuExchangeEvent(connectionHandle, error, mtu);
    }

    int GattClientNimble::HandleMtuExchangeEvent(uint16_t connectionHandle, const struct ble_gatt_error* error, uint16_t mtu)
    {
        if (this->connectionHandle == BLE_HS_CONN_HANDLE_NONE)
        {
            infra::EventDispatcher::Instance().Schedule([this]()
                {
                    onOperationDone(services::OperationStatus::error);
                });
            return BLE_HS_EUNKNOWN;
        }
        assert(this->connectionHandle == connectionHandle);

        infra::EventDispatcher::Instance().Schedule([this, mtu, status = CallbackResultToOperationStatus(error)]()
            {
                auto onDone = std::move(onOperationDone);

                if (this->connectionHandle == BLE_HS_CONN_HANDLE_NONE)
                {
                    onDone(services::OperationStatus::error);
                    return;
                }

                if (status == services::OperationStatus::success)
                {
                    SetAttMtu(mtu);

                    AttMtuExchange::NotifyObservers([](auto& observer)
                        {
                            observer.ExchangedAttMtuSize();
                        });
                }

                onDone(status);
            });

        return 0;
    }
}
