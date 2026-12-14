#include "services/nimble/GapCentralNimble.hpp"
#include "host/ble_gap.h"
#include "host/ble_hs.h"
#include "infra/event/EventDispatcher.hpp"
#include "infra/util/LogAndAbort.hpp"
#include "infra/util/ReallyAssert.hpp"
#include "nimble/ble.h"
#include "services/ble/Gap.hpp"
#include "services/nimble/GapNimbleUtilities.hpp"
#include "services/nimble/LockGuard.hpp"
#include <chrono>
#include <optional>

namespace
{
    services::GapAdvertisingReport ToGapAdvertisingReport(const ble_gap_disc_desc& disc)
    {
        services::GapAdvertisingReport result;

        result.reportType = services::ToAdvertisingReportType(disc.event_type);
        result.gapAddress = services::GapAddress{ services::ToMacAddress(disc.addr), services::ToAddressType(disc.addr.type) };
        result.data.assign(disc.data, disc.data + disc.length_data);
        result.rssi = disc.rssi;

        return result;
    }
}

namespace services
{
    const services::GapConnectionParameters connectionUpdateParameters{
        6, // 7.5 ms
        6, // 7.5 ms
        0,
        50, // 500 ms
    };

    const uint16_t scanningInterval = 0x320; // 500 ms
    const uint16_t scanningWindow = 0x320;   // 500 ms
    const uint16_t minConnectionEventLength = 0;
    const uint16_t maxConnectionEventLength = 0x280; // 400 ms

    GapCentralNimble::GapCentralNimble(const GapNimble::Configuration& configuration)
        : GapNimble(configuration)
        , semaphore(xSemaphoreCreateMutexStatic(&semaphoreBuffer))
    {
        really_assert(semaphore != nullptr);
    }

    GapCentralNimble::~GapCentralNimble()
    {
        vSemaphoreDelete(semaphore);
    }

    void GapCentralNimble::Connect(hal::MacAddress macAddress, services::GapDeviceAddressType addressType, infra::Duration initiatingTimeout)
    {
        AssertStateIs({ services::GapState::standby });

        ble_gap_conn_params connParam{};
        connParam.itvl_min = connectionUpdateParameters.minConnIntMultiplier;
        connParam.itvl_max = connectionUpdateParameters.maxConnIntMultiplier;
        connParam.scan_itvl = scanningInterval;
        connParam.scan_window = scanningWindow;
        connParam.latency = connectionUpdateParameters.slaveLatency;
        connParam.min_ce_len = minConnectionEventLength;
        connParam.max_ce_len = maxConnectionEventLength;
        connParam.supervision_timeout = connectionUpdateParameters.supervisorTimeoutMs;

        auto peerAddr = ToNimBleAddress(macAddress, addressType);
        auto timeoutMs = static_cast<int32_t>(std::chrono::duration_cast<std::chrono::milliseconds>(initiatingTimeout).count());

        auto ret = ble_gap_connect(context.ownAddressType, &peerAddr, timeoutMs, &connParam, GapEventCbForwarder, static_cast<GapNimble*>(this));
        really_assert(ret == 0 || ret == BLE_HS_EALREADY);

        if (ret == 0)
            SetState(services::GapState::initiating);
    }

    void GapCentralNimble::Standby()
    {
        auto ret = ble_gap_conn_cancel();
        if (ret == 0)
            // Will be set to standby in BLE_GAP_EVENT_CONNECT
            return;
        else
            really_assert(ret == BLE_HS_EALREADY);

        ret = ble_gap_disc_cancel();
        if (ret == 0)
        {
            SetState(services::GapState::standby);
            return;
        }
        else
            really_assert(ret == BLE_HS_EALREADY);

        if (context.connectionHandle != BLE_HS_CONN_HANDLE_NONE)
        {
            ret = ble_gap_terminate(context.connectionHandle, BLE_ERR_REM_USER_CONN_TERM);
            really_assert(ret == 0 || ret == BLE_HS_EALREADY);
            // Will be set to standby in BLE_GAP_EVENT_DISCONNECT
        }
    }

    void GapCentralNimble::SetIdentityAddress(services::GapAddress address)
    {
        AssertStateIs({ services::GapState::standby });

        auto addr = ToNimBleAddress(address.address, address.type);
        switch (addr.type)
        {
            case BLE_OWN_ADDR_RANDOM:
            {
                really_assert_with_msg(BLE_ADDR_IS_STATIC(&addr), "Identity address must be a static random address");
                auto ret = ble_hs_id_set_rnd(addr.val);
                really_assert(ret == 0);
                break;
            }
            case BLE_OWN_ADDR_PUBLIC:
                // NimBLE cannot set a custom public address, it uses the public address of the controller.
                LOG_AND_ABORT("Setting a custom public address is not supported on this platform");
            default:
                LOG_AND_ABORT_ENUM(addr.type);
        }

        context.ownAddressType = addr.type;
    }

    void GapCentralNimble::StartDeviceDiscovery()
    {
        AssertStateIs({ services::GapState::standby });

        struct ble_gap_disc_params discParams = {};
        discParams.itvl = scanningInterval;
        discParams.window = scanningWindow;
        discParams.passive = 0;
        discParams.filter_duplicates = 0;

        really_assert(context.connectionHandle == BLE_HS_CONN_HANDLE_NONE);

        auto ret = ble_hs_id_infer_auto(0, &context.ownAddressType);
        really_assert(ret == 0);

        ret = ble_gap_disc(context.ownAddressType, BLE_HS_FOREVER, &discParams, GapEventCbForwarder, static_cast<GapNimble*>(this));
        really_assert(ret == 0);

        SetState(services::GapState::scanning);
    }

    std::optional<hal::MacAddress> GapCentralNimble::ResolvePrivateAddress(hal::MacAddress address) const
    {
        LOG_AND_ABORT_NOT_IMPLEMENTED();
    }

    void GapCentralNimble::SetPrivacyMode(bool enabled)
    {
        AssertStateIs({ services::GapState::standby });
        LOG_AND_ABORT_NOT_IMPLEMENTED();
    }

    void GapCentralNimble::SetDeviceName(infra::BoundedConstString name)
    {
        AssertStateIs({ services::GapState::standby });
        GapNimble::SetDeviceName(name);
    }

    services::GapState GapCentralNimble::DetermineCurrentState() const
    {
        if (ble_gap_disc_active())
            return services::GapState::scanning;
        else if (ble_gap_conn_active())
            return services::GapState::initiating;
        else
            return GapNimble::DetermineCurrentState();
    }

    int GapCentralNimble::OnGapEvent(struct ble_gap_event& event)
    {
        auto result = GapNimble::OnGapEvent(event);

        switch (event.type)
        {
            case BLE_GAP_EVENT_DISC:
                HandleOnDeviceDiscovered(event);
                break;
            case BLE_GAP_EVENT_DISC_COMPLETE:
                HandleOnDiscoverComplete(event);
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

    void GapCentralNimble::HandleOnDeviceDiscovered(struct ble_gap_event& event)
    {
        LockGuard lockGuard(semaphore);

        if (pendingDiscoveredDevices.full())
        {
            HandleOnDiscoveredDeviceDropped();
            return;
        }

        if (pendingDiscoveredDevices.empty())
            infra::EventDispatcher::Instance().Schedule([this]()
                {
                    LockGuard lockGuard(semaphore);
                    while (!pendingDiscoveredDevices.empty())
                    {
                        const auto& report = pendingDiscoveredDevices.front();
                        HandleOnDeviceDiscovered(report);

                        GapCentral::NotifyObservers([&report](auto& obs)
                            {
                                obs.DeviceDiscovered(report);
                            });

                        pendingDiscoveredDevices.pop_front();
                    }
                });

        pendingDiscoveredDevices.push_back(ToGapAdvertisingReport(event.disc));
    }

    void GapCentralNimble::HandleOnDiscoverComplete(struct ble_gap_event& event)
    {
        SetState(services::GapState::standby);
    }

    void GapCentralNimble::HandleOnPairingComplete(struct ble_gap_event& event)
    {
        // Note: this event is called on every encryption change, not just the first time pairing completes.

        infra::EventDispatcher::Instance().Schedule([this, status = PairingCompleteStatus(event)]()
            {
                LockGuard lock(context.semaphore);

                // A successful pairing does not imply a bond: NimBLE only persists keys when both peers
                // requested bonding, so the authoritative storage is the only source of truth here.
                if (status == 0 && IsBondStoredInNimBle(context.peerIdentityAddress))
                {
                    if (AddNewBondToStorageIfNeeded(context.peerIdentityAddress))
                        UpdateNrBonds();
                    else
                        GetBondStorageInteractor().MarkAsRecentlyUsed(context.peerIdentityAddress);

                    UpdateBondName();
                }

                GapPairing::NotifyObservers([status](auto& obs)
                    {
                        obs.PairingResult(status == 0, ToPairingErrorType(status));
                    });
            });
    }

    void GapCentralNimble::HandleOnConnect(struct ble_gap_event* event)
    {
        GapNimble::HandleOnConnect(event);
        SetState(services::GapState::connected);
    }

    void GapCentralNimble::HandleOnConnectFailed(struct ble_gap_event* event)
    {
        SetState(services::GapState::standby);
    }

    void GapCentralNimble::HandleOnDisconnect(struct ble_gap_event* event)
    {
        GapNimble::HandleOnDisconnect(event);
        SetState(services::GapState::standby);
    }

    void GapCentralNimble::HandleOnDeviceDiscovered(const services::GapAdvertisingReport& deviceDiscovered)
    {}

    void GapCentralNimble::HandleOnDiscoveredDeviceDropped()
    {}

    void GapCentralNimble::SetState(services::GapState state)
    {
        infra::EventDispatcher::Instance().Schedule([this, state]()
            {
                GapCentral::NotifyObservers([state](auto& obs)
                    {
                        obs.StateChanged(state);
                    });
            });
    }
}
