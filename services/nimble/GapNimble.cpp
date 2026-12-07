#include "services/nimble/GapNimble.hpp"
#include "host/ble_gap.h"
#include "host/ble_hs.h"
#include "host/ble_sm.h"
#include "infra/event/EventDispatcher.hpp"
#include "infra/util/BoundedString.hpp"
#include "infra/util/LogAndAbort.hpp"
#include "infra/util/ReallyAssert.hpp"
#include "nimble/ble.h"
#include "services/ble/Gap.hpp"
#include "services/gap/ble_svc_gap.h"
#include "services/nimble/GapNimbleUtilities.hpp"
#include "services/nimble/LockGuard.hpp"
#include <cstdint>

namespace services
{
    static_assert(NIMBLE_BLE_CONNECT);         // Required by ble_gap_terminate(), ble_gap_update_params()
    static_assert(NIMBLE_BLE_SM);              // Required by ble_gap_security_initiate(), ble_gap_unpair(), ble_gap_unpair_oldest_peer()
    static_assert(MYNEWT_VAL(BLE_WHITELIST));  // Required by ble_gap_wl_set()
    static_assert(MYNEWT_VAL(BLE_SM_SC_ONLY)); // Required to enforce Secure Connections

    GapNimble::GapNimble(const Configuration& configuration)
        : gapDeviceNameReader(configuration.gapDeviceNameReader)
        , bondStorageInteractor(configuration.bondStorageInteractor)
        , context{ .semaphore = xSemaphoreCreateMutexStatic(&semaphoreBuffers[0]) }
    {
        really_assert(bondStorageInteractor.GetMaxNumberOfBonds() == MaxBondsPerRole);

        SetDeviceName(configuration.deviceName);
        ble_hs_cfg.sm_sc = 1; // Security Manager Secure Connections flag
    }

    services::GapState GapNimble::DetermineCurrentState() const
    {
        return context.connectionHandle != BLE_HS_CONN_HANDLE_NONE ? services::GapState::connected : services::GapState::standby;
    }

    services::GapAddress GapNimble::RetrieveDeviceAddress() const
    {
        ble_addr_t nimbleAddress = { .type = context.ownAddressType };
        int ret = ble_hs_id_copy_addr(nimbleAddress.type, nimbleAddress.val, NULL);
        really_assert_with_msg(ret == 0, "ble_hs_id_copy_addr: %d", ret);
        return services::ToGapAddress(nimbleAddress);
    }

    services::BondStorageInteractor& GapNimble::GetBondStorageInteractor()
    {
        return bondStorageInteractor;
    }

    void GapNimble::AddBondedDevicesToWhitelist()
    {
        ble_addr_t bondedPeers[MYNEWT_VAL_BLE_STORE_MAX_BONDS];
        int numberOfPeers = 0;

        bondStorageInteractor.IterateBondedDevices([&bondedPeers, &numberOfPeers](const services::Bond& bond)
            {
                auto peerAddress = services::ToNimBleAddress(bond.address.address, bond.address.type);
                bondedPeers[numberOfPeers] = peerAddress;
                numberOfPeers++;
            });

        auto activeBondedPeers = numberOfPeers != 0 ? bondedPeers : nullptr;
        auto ret = ble_gap_wl_set(activeBondedPeers, numberOfPeers);
        really_assert_with_msg(ret == 0, "ble_gap_wl_set: %d", ret);
    }

    bool GapNimble::HasBondFor(const services::GapAddress& address)
    {
        return bondStorageInteractor.GetBond(address).has_value();
    }

    bool GapNimble::AddNewBondToStorageIfNeeded(const services::GapAddress& gapAddress)
    {
        if (bondStorageInteractor.GetBond(gapAddress))
            return false;

        if (bondStorageInteractor.Full())
        {
            // This will pre-emptively delete bonds before the SDK's internal storage runs becomes full.
            // This will disconnect the peer if it's currently connected
            auto bondToRemove = bondStorageInteractor.GetLeastRecentlyUsedBond();
            really_assert(bondToRemove.has_value());
            bondStorageInteractor.RemoveBond(bondToRemove->address);
        }

        auto newBond = services::Bond{ gapAddress, "" };
        bondStorageInteractor.AddBond(newBond);

        bondStorageInteractor.AssertBondStoragesAreInSync();

        return true;
    }

    uint8_t GapNimble::GetOwnAddressType() const
    {
        return context.ownAddressType;
    }

    bool GapNimble::IsPairingAllowed() const
    {
        return allowPairing;
    }

    void GapNimble::HandleOnConnect(ble_gap_event* event)
    {
        LockGuard lock(context.semaphore);
        really_assert(!context.pendingRepeatedPairing.has_value());
    }

    void GapNimble::HandleOnDisconnect(ble_gap_event* event)
    {
        {
            LockGuard lock(context.semaphore);
            if (!context.pendingRepeatedPairing.has_value())
                return;
        }

        infra::EventDispatcher::Instance().Schedule([this]()
            {
                LockGuard lock(context.semaphore);
                if (!context.pendingRepeatedPairing.has_value())
                    return; // Has already been cleaned up

                bondStorageInteractor.RemoveBond(context.pendingRepeatedPairing.value());
                context.pendingRepeatedPairing.reset();
            });
    }

    infra::BoundedConstString GapNimble::GetDeviceName() const
    {
        return infra::BoundedConstString(ble_svc_gap_device_name());
    }

    void GapNimble::SetDeviceName(infra::BoundedConstString name)
    {
        // ble_svc_gap_device_name_set() requires zero-terminated, +1 buffer size for zero terminator
        infra::BoundedString::WithStorage<maxDeviceNameLength + 1> zeroTerminatedName;
        zeroTerminatedName.assign(name);
        really_assert(!zeroTerminatedName.full());
        zeroTerminatedName.push_back('\0');

        auto ret = ble_svc_gap_device_name_set(zeroTerminatedName.data());
        really_assert_with_msg(ret == 0, "ble_svc_gap_device_name_set: %d", ret);
    }

    void GapNimble::UpdateBondName()
    {
        if (context.connectionHandle == BLE_HS_CONN_HANDLE_NONE)
            return;

        gapDeviceNameReader.ReadDeviceName(context.connectionHandle, context.peerIdentityAddress,
            [this](infra::ConstByteRange readName, const services::GapAddress& address)
            {
                auto storedBond = bondStorageInteractor.GetBond(address);
                if (!storedBond.has_value())
                    // Bond could've been removed when bond list was full.
                    // In that case there's nothing to store
                    return;

                infra::BoundedConstString storedDeviceName = storedBond->deviceName;
                auto readNameString = infra::ByteRangeAsString(readName);
                if (!readName.empty() && readNameString != storedDeviceName)
                {
                    // Always overwrite stored name in case the peer changed it.
                    bondStorageInteractor.UpdateBondName(address, infra::ByteRangeAsString(readName));
                    storedDeviceName = infra::ByteRangeAsString(readName);
                }

                OnBondNameRead(storedDeviceName);
            });
    }

    int GapNimble::GapEventCbForwarder(struct ble_gap_event* event, void* arg)
    {
        auto* instance = static_cast<GapNimble*>(arg);

        if (instance == nullptr)
            return BLE_HS_EAPP;

        return instance->OnGapEvent(*event);
    }

    int GapNimble::OnGapEvent(ble_gap_event& event)
    {
        infra::Subject<GapEventSink>::NotifyObservers([&event](auto& observer)
            {
                observer.OnGapEvent(event);
            });

        switch (event.type)
        {
            case BLE_GAP_EVENT_CONNECT:
                if (event.connect.status == 0 && event.connect.conn_handle != BLE_HS_CONN_HANDLE_NONE)
                {
                    context.connectionHandle = event.connect.conn_handle;
                    HandleOnConnect(&event);
                }
                else
                    HandleOnConnectFailed(&event);
                break;
            case BLE_GAP_EVENT_DISCONNECT:
                context.connectionHandle = BLE_HS_CONN_HANDLE_NONE;
                HandleOnDisconnect(&event);
                break;
#ifdef BLE_GAP_EVENT_PAIRING_COMPLETE
            case BLE_GAP_EVENT_PAIRING_COMPLETE:
                HandleOnPairingCompleteEvent(&event);
                break;
#endif
            case BLE_GAP_EVENT_ENC_CHANGE:
#ifndef BLE_GAP_EVENT_PAIRING_COMPLETE
                HandleOnPairingCompleteEvent(&event);
#endif
                HandleEncryptionChangeEvent(&event);
                break;
            case BLE_GAP_EVENT_PASSKEY_ACTION:
                HandlePasskeyActionEvent(&event);
                break;
            case BLE_GAP_EVENT_REPEAT_PAIRING:
                return HandleOnRepeatPairing(&event);
            default:
                break;
        }

        return 0;
    }

    int GapNimble::HandleOnRepeatPairing(ble_gap_event* event)
    {
        // BLE_GAP_EVENT_REPEAT_PAIRING fires when an already-bonded peer initiates pairing again.
        // The handler deletes the old bond, then returns BLE_GAP_REPEAT_PAIRING_RETRY to accept the new pairing attempt.
        // This typically only occurs in circumstances such as: security level changed, storage corruption, addresses changed.

        ble_gap_conn_desc connectionDescriptor = GetConnectionDescriptorOrAbort(event->repeat_pairing.conn_handle);
        auto ret = ble_store_util_delete_peer(&connectionDescriptor.peer_id_addr);
        really_assert_with_msg(ret == 0, "ble_store_util_delete_peer: %d", ret);

        // The bond lists are now not in sync. Keep track of pairing so that it can be resolved.
        LockGuard lock(context.semaphore);
        really_assert(!context.pendingRepeatedPairing.has_value());
        context.pendingRepeatedPairing = ToGapAddress(connectionDescriptor.peer_id_addr);

        return BLE_GAP_REPEAT_PAIRING_RETRY;
    }

    void GapNimble::HandleOnPairingCompleteEvent(ble_gap_event* event)
    {
        if (PairingCompleteStatus(*event) != 0)
            return;

        LockGuard lock(context.semaphore);
        ble_gap_conn_desc desc = GetConnectionDescriptorOrAbort(PairingCompleteConnectionHandle(*event));
        context.peerIdentityAddress = ToGapAddress(desc.peer_id_addr);
    }

    void GapNimble::HandleEncryptionChangeEvent(ble_gap_event* event)
    {
        LockGuard lock(context.semaphore);
        if (!context.pendingRepeatedPairing.has_value())
            return;

        // The old bond was deleted from the authoritative storage when the repeated pairing started.
        // It is only restored when the new pairing actually bonded; the peer may have paired without bonding.
        if (event->enc_change.status == 0 && IsBondStoredInNimBle(context.pendingRepeatedPairing.value()))
        {
            context.pendingRepeatedPairing.reset();
            return;
        }

        infra::EventDispatcher::Instance().Schedule([this]()
            {
                LockGuard lock(context.semaphore);
                if (!context.pendingRepeatedPairing.has_value())
                    return; // Has already been cleaned up

                bondStorageInteractor.RemoveBond(context.pendingRepeatedPairing.value());
                context.pendingRepeatedPairing.reset();
            });
    }

    void GapNimble::HandlePasskeyActionEvent(ble_gap_event* event)
    {
        really_assert(event->passkey.params.action == BLE_SM_IOACT_NUMCMP);

        infra::EventDispatcher::Instance().Schedule([this, numcmp = event->passkey.params.numcmp]()
            {
                GapPairing::NotifyObservers([numcmp](auto& obs)
                    {
                        obs.AuthenticationRequired(true, static_cast<uint32_t>(numcmp));
                    });
            });
    }

    uint16_t GapNimble::GetConnectionHandle() const
    {
        return context.connectionHandle;
    }

    void GapNimble::PairAndBond()
    {
        auto ret = ble_gap_security_initiate(context.connectionHandle);
        really_assert_with_msg(ret == 0, "ble_gap_security_initiate: %d", ret);
    }

    void GapNimble::AllowPairing(bool allow)
    {
        AssertStateIs({ services::GapState::standby });
        allowPairing = allow;
    }

    void GapNimble::SetSecurityMode(SecurityMode mode, SecurityLevel level)
    {
        AssertStateIs({ services::GapState::standby });
        really_assert(mode == SecurityMode::mode1);
        really_assert_with_msg(ToSecureConnectionsEnforcement(level) != SecureConnectionsEnforcement::notSupported, "Legacy Pairing is not supported with current nimble build configuration");
        ble_hs_cfg.sm_mitm = IsMITMRequested(level) ? 1 : 0;
    }

    void GapNimble::SetIoCapabilities(IoCapabilities caps)
    {
        AssertStateIs({ services::GapState::standby });
        switch (caps)
        {
            case IoCapabilities::display:
                ble_hs_cfg.sm_io_cap = BLE_HS_IO_DISPLAY_ONLY;
                break;
            case IoCapabilities::displayYesNo:
                ble_hs_cfg.sm_io_cap = BLE_HS_IO_DISPLAY_YESNO;
                break;
            case IoCapabilities::keyboard:
                ble_hs_cfg.sm_io_cap = BLE_HS_IO_KEYBOARD_ONLY;
                break;
            case IoCapabilities::none:
                ble_hs_cfg.sm_io_cap = BLE_HS_IO_NO_INPUT_OUTPUT;
                break;
            case IoCapabilities::keyboardDisplay:
                ble_hs_cfg.sm_io_cap = BLE_HS_IO_KEYBOARD_DISPLAY;
                break;
            default:
                LOG_AND_ABORT_ENUM(caps);
                break;
        }
    }

    void GapNimble::AuthenticateWithPasskey(uint32_t passkey)
    {
        LOG_AND_ABORT_NOT_IMPLEMENTED();
    }

    void GapNimble::NumericComparisonConfirm(bool accept)
    {
        AssertStateIs({ services::GapState::standby, services::GapState::connected });

        if (context.connectionHandle == BLE_HS_CONN_HANDLE_NONE)
            return;

        ble_sm_io io{};
        io.action = BLE_SM_IOACT_NUMCMP;
        io.numcmp_accept = static_cast<uint8_t>(accept ? 1 : 0);

        auto ret = ble_sm_inject_io(context.connectionHandle, &io);

        // BLE_HS_ENOENT is returned when the pairing procedure is nonexistent
        // (for example, this can happen when the peer already rejected numeric comparison)
        if (accept)
            really_assert_with_msg(ret == 0 || ret == BLE_HS_ENOENT, "ble_sm_inject_io: %d", ret);
        else
            really_assert_with_msg(ret == 0 || ret == BLE_HS_SM_US_ERR(BLE_SM_ERR_NUMCMP) || ret == BLE_HS_ENOENT, "ble_sm_inject_io: %d", ret);

        if (ret != 0)
            OnNumericComparisonConfirmFailed(ret);
    }

    void GapNimble::GenerateOutOfBandData()
    {
        LOG_AND_ABORT_NOT_IMPLEMENTED();
    }

    void GapNimble::SetOutOfBandData(const services::GapOutOfBandData& outOfBandData)
    {
        LOG_AND_ABORT_NOT_IMPLEMENTED();
    }

    void GapNimble::RemoveAllBonds()
    {
        AssertStateIs({ services::GapState::standby });
        bondStorageInteractor.RemoveAllBonds();
        bondStorageInteractor.AssertBondStoragesAreInSync();
        really_assert(bondStorageInteractor.GetNumberOfBonds() == 0);
        UpdateNrBonds();
    }

    void GapNimble::RemoveBondWithAddress(services::GapAddress gapAddress)
    {
        AssertStateIs({ services::GapState::standby });
        bondStorageInteractor.RemoveBond(gapAddress);
        bondStorageInteractor.AssertBondStoragesAreInSync();
        UpdateNrBonds();
    }

    std::size_t GapNimble::GetMaxNumberOfBonds() const
    {
        return bondStorageInteractor.GetMaxNumberOfBonds();
    }

    std::size_t GapNimble::GetNumberOfBonds() const
    {
        return bondStorageInteractor.GetNumberOfBonds();
    }

    void GapNimble::UpdateNrBonds()
    {
        auto nrBonds = this->GetNumberOfBonds();

        infra::EventDispatcher::Instance().Schedule([this, nrBonds]()
            {
                services::GapBonding::NotifyObservers([nrBonds](auto& obs)
                    {
                        obs.NumberOfBondsChanged(nrBonds);
                    });
            });
    }

    bool GapNimble::IsDeviceBonded(hal::MacAddress address, services::GapDeviceAddressType addressType) const
    {
        LOG_AND_ABORT_NOT_IMPLEMENTED();
    }

    infra::MemoryRange<const services::Bond> GapNimble::GetBondList() const
    {
        bondList.clear();
        bondStorageInteractor.IterateBondedDevices([this](const services::Bond& bond)
            {
                bondList.push_back(bond);
            });

        return bondList.range();
    }

    bool GapNimble::IsBondListPersisted() const
    {
        return bondStorageInteractor.IsStoragePersisted();
    }

    void GapNimble::UsePrivateAddress(bool enable)
    {
        uint8_t addressType;
        auto ret = ble_hs_id_infer_auto(enable, &addressType);
        really_assert_with_msg(ret == 0, "ble_hs_id_infer_auto: %d", ret);
        context.ownAddressType = addressType;
    }
}
