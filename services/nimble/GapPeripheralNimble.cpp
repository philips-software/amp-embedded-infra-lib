#include "services/nimble/GapPeripheralNimble.hpp"
#include "host/ble_gap.h"
#include "host/ble_hs.h"
#include "infra/event/EventDispatcher.hpp"
#include "infra/util/ReallyAssert.hpp"
#include "nimble/ble.h"
#include "services/nimble/GapNimbleUtilities.hpp"
#include "services/nimble/LockGuard.hpp"

namespace services
{
    static_assert(NIMBLE_BLE_ADVERTISE && !MYNEWT_VAL(BLE_EXT_ADV)); // Required by ble_gap_adv_start(), ble_gap_adv_stop(), ble_gap_adv_set_data(), ble_gap_adv_rsp_set_data()

    GapPeripheralNimble::GapPeripheralNimble(const GapNimble::Configuration& configuration)
        : GapNimble(configuration)
    {}

    services::GapState GapPeripheralNimble::DetermineCurrentState() const
    {
        if (ble_gap_adv_active())
            return services::GapState::advertising;

        return GapNimble::DetermineCurrentState();
    }

    services::GapAddress GapPeripheralNimble::GetAdvertisingAddress() const
    {
        really_assert_with_msg(context.ownAddressType == BLE_OWN_ADDR_PUBLIC || context.ownAddressType == BLE_OWN_ADDR_RANDOM, "Advertising address with privacy is not supported");
        return RetrieveDeviceAddress();
    }

    services::GapAddress GapPeripheralNimble::GetIdentityAddress() const
    {
        return RetrieveDeviceAddress();
    }

    void GapPeripheralNimble::SetIdentityAddress(services::GapAddress address)
    {
        AssertStateIs({ services::GapState::standby });

        auto addr = ToNimBleAddress(address);
        // NimBLE cannot set a custom public address, it uses the public address of the controller.
        really_assert_with_msg(addr.type == BLE_OWN_ADDR_RANDOM, "Setting a custom public address is not supported on this platform");
        really_assert_with_msg(BLE_ADDR_IS_STATIC(&addr), "Identity address must be a static random address");

        auto ret = ble_hs_id_set_rnd(addr.val);
        really_assert_with_msg(ret == 0, "ble_hs_id_set_rnd: %d", ret);

        context.ownAddressType = addr.type;
    }

    void GapPeripheralNimble::SetAdvertisementData(infra::ConstByteRange data)
    {
        advertisementData.assign(data);
    }

    infra::ConstByteRange GapPeripheralNimble::GetAdvertisementData() const
    {
        return infra::MakeRange(advertisementData);
    }

    void GapPeripheralNimble::SetScanResponseData(infra::ConstByteRange data)
    {
        scanResponseData.assign(data);
    }

    infra::ConstByteRange GapPeripheralNimble::GetScanResponseData() const
    {
        return infra::MakeRange(scanResponseData);
    }

    void GapPeripheralNimble::Advertise(services::GapAdvertisementType type, AdvertisementIntervalMultiplier multiplier)
    {
        AssertStateIs({ services::GapState::standby });
        really_assert_with_msg(
            multiplier >= advertisementIntervalMultiplierMin && multiplier <= advertisementIntervalMultiplierMax,
            "Invalid advertisement interval multiplier: %d", static_cast<int>(multiplier));

        AddBondedDevicesToWhitelist();
        UpdateAdvertisementData();
        UpdateScanResponseData();

        struct ble_gap_adv_params advParams = {};

        if (type == services::GapAdvertisementType::advInd)
            advParams.conn_mode = BLE_GAP_CONN_MODE_UND;
        else
            advParams.conn_mode = BLE_GAP_CONN_MODE_NON;

        if (IsPairingAllowed())
            advParams.filter_policy = BLE_HCI_ADV_FILT_NONE;
        else
            advParams.filter_policy = BLE_HCI_ADV_FILT_CONN;

        advParams.disc_mode = BLE_GAP_DISC_MODE_GEN;
        advParams.itvl_min = multiplier;
        advParams.itvl_max = multiplier;

        auto ret = ble_gap_adv_start(GetOwnAddressType(), NULL, BLE_HS_FOREVER, &advParams, GapEventCbForwarder, static_cast<GapNimble*>(this));
        really_assert_with_msg(ret == 0, "ble_gap_adv_start: %d", ret);
        SetState(services::GapState::advertising);
    }

    void GapPeripheralNimble::Standby()
    {
        if (ble_gap_adv_active())
        {
            auto ret = ble_gap_adv_stop();
            really_assert_with_msg(ret == 0, "ble_gap_adv_stop: %d", ret);
        }
        else if (GetConnectionHandle() != BLE_HS_CONN_HANDLE_NONE)
        {
            auto ret = ble_gap_terminate(GetConnectionHandle(), BLE_ERR_REM_USER_CONN_TERM);
            really_assert_with_msg(ret == 0, "ble_gap_terminate: %d", ret);
            return;
        }

        SetState(services::GapState::standby);
    }

    void GapPeripheralNimble::SetConnectionParameters(const services::GapConnectionParameters& connParam)
    {
        really_assert(GetConnectionHandle() != BLE_HS_CONN_HANDLE_NONE);

        ble_gap_upd_params params = {
            .itvl_min = connParam.minConnIntMultiplier,
            .itvl_max = connParam.maxConnIntMultiplier,
            .latency = connParam.slaveLatency,
            .supervision_timeout = static_cast<uint16_t>(connParam.supervisorTimeoutMs / 10U),
            .min_ce_len = BLE_GAP_INITIAL_CONN_MIN_CE_LEN,
            .max_ce_len = BLE_GAP_INITIAL_CONN_MAX_CE_LEN
        };

        auto ret = ble_gap_update_params(GetConnectionHandle(), &params);
        really_assert_with_msg(ret == 0, "ble_gap_update_params: %d", ret);
    }

    void GapPeripheralNimble::SetDeviceName(infra::BoundedConstString name)
    {
        AssertStateIs({ services::GapState::standby });
        GapNimble::SetDeviceName(name);
    }

    void GapPeripheralNimble::HandleOnConnect(struct ble_gap_event* event)
    {
        GapNimble::HandleOnConnect(event);
        SetState(services::GapState::connected);
    }

    void GapPeripheralNimble::HandleOnConnectFailed(struct ble_gap_event* event)
    {
        SetState(services::GapState::standby);
    }

    void GapPeripheralNimble::HandleOnDisconnect(struct ble_gap_event* event)
    {
        GapNimble::HandleOnDisconnect(event);
        SetState(services::GapState::standby);
    }

    int GapPeripheralNimble::OnGapEvent(struct ble_gap_event& event)
    {
        auto result = GapNimble::OnGapEvent(event);

        switch (event.type)
        {
            case BLE_GAP_EVENT_ADV_COMPLETE:
                HandleOnAdvertisingComplete(event);
                break;
#ifdef BLE_GAP_EVENT_PAIRING_COMPLETE
            case BLE_GAP_EVENT_PAIRING_COMPLETE:
#else
            case BLE_GAP_EVENT_ENC_CHANGE:
#endif
                HandleOnPairingComplete(event);
                break;
            default:
                break;
        }

        return result;
    }

    void GapPeripheralNimble::HandleOnAdvertisingComplete(struct ble_gap_event& event)
    {
        SetState(services::GapState::standby);
    }

    void GapPeripheralNimble::HandleOnPairingComplete(struct ble_gap_event& event)
    {
        // Note: this event is called on every encryption change, not just the first time pairing completes.

        infra::EventDispatcher::Instance().Schedule([this, status = PairingCompleteStatus(event)]()
            {
                LockGuard lock(context.semaphore);

                bool shouldNotifyObservers = false;
                // A successful pairing does not imply a bond: NimBLE only persists keys when both peers
                // requested bonding, so the authoritative storage is the only source of truth here.
                if (status == 0 && IsBondStoredInNimBle(context.peerIdentityAddress))
                {
                    if (AddNewBondToStorageIfNeeded(context.peerIdentityAddress))
                    {
                        UpdateNrBonds();
                        shouldNotifyObservers = true; // This was a new pairing attempt
                    }
                    else
                        GetBondStorageInteractor().MarkAsRecentlyUsed(context.peerIdentityAddress);

                    UpdateBondName();
                }
                else
                    // Always notify observers on a failed pairing attempt.
                    shouldNotifyObservers = true;

                if (shouldNotifyObservers)
                    // Note: currently repeated pairing does not notify observers
                    GapPairing::NotifyObservers([status](auto& obs)
                        {
                            obs.PairingResult(status == 0, ToPairingErrorType(status));
                        });
            });
    }

    void GapPeripheralNimble::UpdateAdvertisementData()
    {
        auto ret = ble_gap_adv_set_data(advertisementData.begin(), advertisementData.size());
        really_assert_with_msg(ret == 0, "ble_gap_adv_set_data: %d", ret);
    }

    void GapPeripheralNimble::UpdateScanResponseData()
    {
        auto ret = ble_gap_adv_rsp_set_data(scanResponseData.begin(), scanResponseData.size());
        really_assert_with_msg(ret == 0, "ble_gap_adv_rsp_set_data: %d", ret);
    }

    void GapPeripheralNimble::SetState(services::GapState newState)
    {
        infra::EventDispatcher::Instance().Schedule([this, newState]()
            {
                GapPeripheral::NotifyObservers([newState](auto& obs)
                    {
                        obs.StateChanged(newState);
                    });
            });
    }
}
