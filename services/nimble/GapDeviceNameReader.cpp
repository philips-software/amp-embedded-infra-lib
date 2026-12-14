#include "services/nimble/GapDeviceNameReader.hpp"
#include "host/ble_hs.h"
#include "infra/event/EventDispatcher.hpp"
#include "infra/util/LogAndAbort.hpp"
#include "infra/util/ReallyAssert.hpp"
#include "services/ble/Gatt.hpp"
#include "services/nimble/GapNimbleUtilities.hpp"

namespace
{
    ble_uuid_any_t deviceNameNimbleUuid = services::ToNimbleUuid(services::uuid::deviceName);
    constexpr uint16_t handleRangeStart = 0x0001;
    constexpr uint16_t handleRangeEnd = 0xFFFF;
}

namespace services
{
    // Reads the GAP Device Name using ble_gattc_read_by_uuid followed by ble_gattc_read_long.
    // This avoids a full service/characteristic discovery, reducing BLE round trips to two
    // operations: one read-by-type to locate the Device Name handle, then one (or more)
    // read-long to fetch the value.

    GapDeviceNameReader::GapDeviceNameReader(infra::ClaimableResource& gattClientResource)
        : gattClientResource(gattClientResource)
        , contexts(MakeContexts(gattClientResource, std::make_index_sequence<maxConcurrentReads>{}))
    {}

    void GapDeviceNameReader::ReadDeviceName(uint16_t connectionHandle, const services::GapAddress& peerAddress, const DeviceNameReadCallback& onDeviceNameRead)
    {
        really_assert(connectionHandle != BLE_HS_CONN_HANDLE_NONE);

        auto& context = GetNextContext();
        context.connectionHandle = connectionHandle;
        context.onDeviceNameRead = decltype(context.onDeviceNameRead){ onDeviceNameRead };
        context.peerAddress = peerAddress;

        context.claimer.Claim([this, &context]()
            {
                StartRead(context);
            });
    }

    GapDeviceNameReader::Context& GapDeviceNameReader::GetNextContext()
    {
        for (auto& context : contexts)
            if (!context.claimer.IsClaimed() && !context.claimer.IsQueued())
                return context;

        LOG_AND_ABORT("GapDeviceNameReader: no free context available");
    }

    void GapDeviceNameReader::StartRead(Context& context)
    {
        really_assert(currentContext == nullptr);
        currentContext = &context;
        context.deviceNameHandle = 0;

        nameBuffer.clear();

        auto currentAddress = GetPeerAddressForConnectionSafe(context.connectionHandle);
        if (!currentAddress.has_value() || context.peerAddress != *currentAddress)
        {
            onDeviceNameReadDone();
            return;
        }

        auto ret = ble_gattc_read_by_uuid(context.connectionHandle, handleRangeStart, handleRangeEnd, &deviceNameNimbleUuid.u, &ReadByUuidCallbackStatic, this);
        really_assert(ret == 0 || ret == BLE_HS_ENOTCONN);
        if (ret == BLE_HS_ENOTCONN)
            onDeviceNameReadDone();
    }

    void GapDeviceNameReader::onDeviceNameReadDone()
    {
        really_assert(currentContext != nullptr);
        auto& context = *currentContext;
        infra::EventDispatcher::Instance().Schedule([this, &context]()
            {
                really_assert(currentContext == &context);
                really_assert(context.claimer.IsClaimed());

                // Protect against case where the connection handle was reused during after disconnect and new connect.
                auto currentAddress = GetPeerAddressForConnectionSafe(context.connectionHandle);
                if (!currentAddress.has_value() || context.peerAddress != currentAddress.value())
                {
                    context.onDeviceNameRead(infra::ConstByteRange(), context.peerAddress);
                    ResetContext(context);
                    return;
                }

                context.onDeviceNameRead(infra::StringAsByteRange(this->nameBuffer), context.peerAddress);
                ResetContext(context);
            });
    }

    void GapDeviceNameReader::ResetContext(Context& context)
    {
        context.connectionHandle = BLE_HS_CONN_HANDLE_NONE;
        context.peerAddress = services::GapAddress();
        context.deviceNameHandle = 0;
        currentContext = nullptr;

        context.claimer.Release(); // Needs to happen last
    }

    int GapDeviceNameReader::ReadByUuidCallbackStatic(uint16_t connectionHandle, const struct ble_gatt_error* error, struct ble_gatt_attr* attr, void* arg)
    {
        static_cast<GapDeviceNameReader*>(arg)->ReadByUuidCallback(error, attr);
        return 0;
    }

    int GapDeviceNameReader::ReadLongCallbackStatic(uint16_t connectionHandle, const struct ble_gatt_error* error, struct ble_gatt_attr* attr, void* arg)
    {
        static_cast<GapDeviceNameReader*>(arg)->ReadLongCallback(error, attr);
        return 0;
    }

    void GapDeviceNameReader::ReadByUuidCallback(const struct ble_gatt_error* error, struct ble_gatt_attr* attr)
    {
        really_assert(currentContext != nullptr);
        really_assert(error != nullptr);
        auto& context = *currentContext;

        if (error->status == 0)
        {
            really_assert(attr != nullptr);
            context.deviceNameHandle = attr->handle;
        }
        else if (error->status == BLE_HS_EDONE)
        {
            if (context.deviceNameHandle == 0)
                // This will happen if the device does not have a Device Name characteristic
                // for some reason. Silently ignore instead of crashing.
                onDeviceNameReadDone();
            else
                infra::EventDispatcher::Instance().Schedule([this, &context]()
                    {
                        really_assert(currentContext != nullptr);
                        really_assert(context.claimer.IsClaimed());

                        auto ret = ble_gattc_read_long(context.connectionHandle, context.deviceNameHandle, 0, &ReadLongCallbackStatic, this);
                        really_assert(ret == 0 || ret == BLE_HS_ENOTCONN);
                        if (ret == BLE_HS_ENOTCONN)
                        {
                            onDeviceNameReadDone();
                        }
                    });
        }
        else
            onDeviceNameReadDone();
    }

    void GapDeviceNameReader::ReadLongCallback(const struct ble_gatt_error* error, struct ble_gatt_attr* attr)
    {
        really_assert(currentContext != nullptr);
        really_assert(error != nullptr);

        if (error->status == 0)
        {
            really_assert(attr != nullptr);
            auto nameRange = services::ToByteRange(attr->om);
            nameBuffer.append(nameRange.begin(), nameRange.end()); // This will automatically truncate
        }
        else
            onDeviceNameReadDone();
    }
}
