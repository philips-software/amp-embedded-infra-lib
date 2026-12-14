#include "services/nimble/GapNimbleUtilities.hpp"
#include "infra/util/ReallyAssert.hpp"

namespace services
{
    bool IsMasterConnection(uint16_t handle)
    {
        ble_gap_conn_desc connectionDescriptor = GetConnectionDescriptorOrAbort(handle);
        return connectionDescriptor.role == BLE_GAP_ROLE_MASTER;
    }

    ble_gap_conn_desc GetConnectionDescriptorOrAbort(uint16_t handle)
    {
        ble_gap_conn_desc connectionDescriptor;
        auto ret = ble_gap_conn_find(handle, &connectionDescriptor);
        really_assert_with_msg(ret == 0, "ble_gap_conn_find: %d", ret);
        return connectionDescriptor;
    }

    std::optional<services::GapAddress> GetPeerAddressForConnectionSafe(uint16_t connectionHandle)
    {
        ble_gap_conn_desc connectionDescriptor;
        auto ret = ble_gap_conn_find(connectionHandle, &connectionDescriptor);
        if (ret != 0)
            return std::nullopt;

        return ToGapAddress(connectionDescriptor.peer_id_addr);
    }

    bool IsPeerWithAddressConnected(const services::GapAddress& address)
    {
        auto peerAddress = services::ToNimBleAddress(address.address, address.type);
        auto ret = ble_gap_conn_find_by_addr(&peerAddress, nullptr);
        really_assert_with_msg(ret == 0 || ret == BLE_HS_ENOTCONN, "ble_gap_conn_find_by_addr: %d", ret);
        return ret == 0;
    }

    bool IsBondStoredInNimBle(const services::GapAddress& address)
    {
        ble_store_key_sec key{};
        key.peer_addr = services::ToNimBleAddress(address.address, address.type);

        ble_store_value_sec value{};
        auto ret = ble_store_read_our_sec(&key, &value);

        if (ret == BLE_HS_ENOENT)
            return false;

        really_assert_with_msg(ret == 0, "ble_store_read_our_sec: %d", ret);
        return true;
    }
}
