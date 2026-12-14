#include "services/nimble/AuthoritativeBondStorageNimble.hpp"
#include "services/ble/Gap.hpp"
#include "services/nimble/GapNimbleUtilities.hpp"

namespace
{
    void SafelyRemoveBond(const ble_addr_t& address)
    {
        if (ble_hs_is_enabled())
        {
            // Fully unpair so the controller privacy/resolving-list entry
            // is removed in addition to the NimBLE host security records.
            // This will disconnect the peer if it is currently connected.
            // This is only available when the BLE stack is enabled.
            auto ret = ble_gap_unpair(&address);
            really_assert_with_msg(ret == 0, "ble_gap_unpair: %d", ret);
        }
        else
        {
            // The controller's resolving list is volatile and gets cleared on stack
            // startup, then rebuilt from the host store's remaining bonds, so deleting
            // only the host store entry is safe and cannot leave a stale entry behind.
            // This allows the synchroniser to clear bonds before the stack is up.
            auto ret = ble_store_util_delete_peer(&address);
            really_assert_with_msg(ret == 0, "ble_store_util_delete_peer: %d", ret);
        }
    }

    void SafelyRemoveBond(const services::GapAddress& address)
    {
        auto nimbleAddress = services::ToNimBleAddress(address);
        SafelyRemoveBond(nimbleAddress);
    }
}

namespace services
{
    AuthoritativeBondStorageNimble::AuthoritativeBondStorageNimble()
    {}

    void AuthoritativeBondStorageNimble::BondStorageSynchronizerCreated(services::BondStorageSynchronizer& manager)
    {}

    void AuthoritativeBondStorageNimble::RemoveBond(const services::GapAddress& address)
    {
        SafelyRemoveBond(address);
    }

    void AuthoritativeBondStorageNimble::RemoveAllBonds()
    {
        // Not using ble_store_clear() because it only deletes bond data from the NimBLE host store.
        // It does not send any HCI commands to the BLE controller.
        // This leaves stale entries in some controller-level data structures like the resolving list.

        ble_addr_t bondedPeers[MYNEWT_VAL_BLE_STORE_MAX_BONDS];
        int numPeers = 0;

        auto ret = ble_store_util_bonded_peers(bondedPeers, &numPeers, MYNEWT_VAL_BLE_STORE_MAX_BONDS);
        really_assert_with_msg(ret == 0, "ble_store_util_bonded_peers: %d", ret);

        for (int i = 0; i < numPeers; ++i)
            SafelyRemoveBond(bondedPeers[i]);
    }

    void AuthoritativeBondStorageNimble::RemoveBondIf(const infra::Function<bool(const services::GapAddress&)>& onAddress)
    {
        ble_addr_t bondedPeers[MYNEWT_VAL_BLE_STORE_MAX_BONDS];
        int numPeers = 0;

        auto ret = ble_store_util_bonded_peers(bondedPeers, &numPeers, MYNEWT_VAL_BLE_STORE_MAX_BONDS);
        really_assert_with_msg(ret == 0, "ble_store_util_bonded_peers: %d", ret);

        for (int i = 0; i < numPeers; ++i)
        {
            auto gapAddress = services::ToGapAddress(bondedPeers[i]);
            if (onAddress(gapAddress))
                SafelyRemoveBond(bondedPeers[i]);
        }
    }

    uint32_t AuthoritativeBondStorageNimble::GetNumberOfBonds() const
    {
        ble_addr_t bondedPeers[MYNEWT_VAL_BLE_STORE_MAX_BONDS];
        int numPeers = 0;

        auto ret = ble_store_util_bonded_peers(bondedPeers, &numPeers, MYNEWT_VAL_BLE_STORE_MAX_BONDS);
        really_assert_with_msg(ret == 0, "ble_store_util_bonded_peers: %d", ret);

        return static_cast<uint32_t>(numPeers);
    }

    uint32_t AuthoritativeBondStorageNimble::GetMaxNumberOfBonds() const
    {
        return MYNEWT_VAL_BLE_STORE_MAX_BONDS;
    }

    bool AuthoritativeBondStorageNimble::IsBondStored(const services::GapAddress& address) const
    {
        return IsBondStoredInNimBle(address);
    }

    void AuthoritativeBondStorageNimble::IterateBondedDevices(const infra::Function<void(const services::GapAddress&)>& onBond)
    {
        ble_addr_t bondedPeers[MYNEWT_VAL_BLE_STORE_MAX_BONDS];
        int numPeers = 0;

        auto ret = ble_store_util_bonded_peers(bondedPeers, &numPeers, MYNEWT_VAL_BLE_STORE_MAX_BONDS);
        really_assert_with_msg(ret == 0, "ble_store_util_bonded_peers: %d", ret);

        for (int i = 0; i < numPeers; ++i)
            onBond(services::ToGapAddress(bondedPeers[i]));

        int numPeersAfter = 0;
        ret = ble_store_util_bonded_peers(bondedPeers, &numPeersAfter, MYNEWT_VAL_BLE_STORE_MAX_BONDS);
        really_assert_with_msg(ret == 0, "ble_store_util_bonded_peers: %d", ret);
        really_assert(numPeersAfter == numPeers); // This iteration is not CRUD safe
    }
}
