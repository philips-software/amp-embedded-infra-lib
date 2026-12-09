#ifndef SERVICES_GAP_DEVICE_NAME_READER_HPP
#define SERVICES_GAP_DEVICE_NAME_READER_HPP

#include "host/ble_gatt.h"
#include "host/ble_hs.h"
#include "infra/event/ClaimableResource.hpp"
#include "infra/util/AutoResetFunction.hpp"
#include "infra/util/BoundedString.hpp"
#include "services/ble/Gap.hpp"
#include <array>
#include <cstdint>
#include <utility>

namespace services
{
    class GapDeviceNameReader
    {
    public:
        static constexpr std::size_t maxConcurrentReads = 4;
        using DeviceNameReadCallback = infra::Function<void(infra::ConstByteRange name, const services::GapAddress& address)>;

        explicit GapDeviceNameReader(infra::ClaimableResource& gattClientResource);
        void ReadDeviceName(uint16_t connectionHandle, const services::GapAddress& peerAddress, const DeviceNameReadCallback& onDeviceNameRead);

    private:
        // Groups all state required to service a single read operation. The peer's GAP address is stored
        // here because a connection handle can be reused for a different peer between the moment a read is
        // requested and the moment it is actually serviced; retaining the address lets us confirm we are
        // still talking to the same peer before reporting a bond name.
        struct Context
        {
            explicit Context(infra::ClaimableResource& resource)
                : claimer(resource)
            {}

            infra::ClaimableResource::Claimer claimer;
            infra::AutoResetFunction<void(infra::ConstByteRange name, const services::GapAddress& address), sizeof(DeviceNameReadCallback)> onDeviceNameRead;
            uint16_t connectionHandle = BLE_HS_CONN_HANDLE_NONE;
            services::GapAddress peerAddress;
            uint16_t deviceNameHandle = 0;
        };

        template<std::size_t... Indices>
        static std::array<Context, maxConcurrentReads> MakeContexts(infra::ClaimableResource& resource, std::index_sequence<Indices...>);

        Context& GetNextContext();
        void StartRead(Context& context);
        void onDeviceNameReadDone();
        void ResetContext(Context& context);

        static int ReadByUuidCallbackStatic(uint16_t connectionHandle, const struct ble_gatt_error* error, struct ble_gatt_attr* attr, void* arg);
        static int ReadLongCallbackStatic(uint16_t connectionHandle, const struct ble_gatt_error* error, struct ble_gatt_attr* attr, void* arg);

        void ReadByUuidCallback(const struct ble_gatt_error* error, struct ble_gatt_attr* attr);
        void ReadLongCallback(const struct ble_gatt_error* error, struct ble_gatt_attr* attr);

    private:
        infra::ClaimableResource& gattClientResource;
        std::array<Context, maxConcurrentReads> contexts;
        Context* currentContext = nullptr;
        infra::BoundedString::WithStorage<32> nameBuffer;
    };

    template<std::size_t... Indices>
    std::array<GapDeviceNameReader::Context, GapDeviceNameReader::maxConcurrentReads> GapDeviceNameReader::MakeContexts(infra::ClaimableResource& resource, std::index_sequence<Indices...>)
    {
        return { { (static_cast<void>(Indices), Context{ resource })... } };
    }
}

#endif // SERVICES_GAP_DEVICE_NAME_READER_HPP
