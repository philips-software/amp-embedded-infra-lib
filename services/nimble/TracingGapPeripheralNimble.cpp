#include "services/nimble/TracingGapPeripheralNimble.hpp"
#include "infra/util/ReallyAssert.hpp"
#include "services/nimble/GapNimbleUtilities.hpp"

namespace
{
    ble_gap_conn_desc GetConnectionDescriptorOrAbort(uint16_t connHandle)
    {
        ble_gap_conn_desc desc;
        int ret = ble_gap_conn_find(connHandle, &desc);
        really_assert_with_msg(ret == 0, "ble_gap_conn_find: %d", ret);
        return desc;
    }

    void TraceConnectionDescriptor(services::Tracer& tracer, const ble_gap_conn_desc& desc, uint16_t connHandle)
    {
        tracer.Trace() << "\tConnection handle   : " << infra::hex << connHandle;
        tracer.Trace() << "\tConnection interval : " << desc.conn_itvl;
        tracer.Trace() << "\tConnection latency  : " << desc.conn_latency;
        tracer.Trace() << "\tSupervision timeout : " << desc.supervision_timeout;
    }
}

namespace services
{
    TracingGapPeripheralNimble::TracingGapPeripheralNimble(const GapNimble::Configuration& configuration, services::Tracer& tracer)
        : GapPeripheralNimble(configuration)
        , tracer(tracer)
    {}

    void TracingGapPeripheralNimble::Advertise(services::GapAdvertisementType type, AdvertisementIntervalMultiplier multiplier)
    {
        tracer.Trace() << "GapPeripheral::Advertise, type: "
                       << static_cast<int>(type)
                       << ", interval multiplier: "
                       << static_cast<int>(multiplier);
        GapPeripheralNimble::Advertise(type, multiplier);
    }

    int TracingGapPeripheralNimble::OnGapEvent(ble_gap_event& event)
    {
        // Note: For meaning of host error codes see: https://mynewt.apache.org/latest/network/ble_hs/ble_hs_return_codes.html
        switch (event.type)
        {
            case BLE_GAP_EVENT_CONNECT:
                if (event.connect.status == 0 && event.connect.conn_handle != BLE_HS_CONN_HANDLE_NONE)
                    tracer.Trace() << "GapPeripheral::Event: Connected, conn_handle: " << event.connect.conn_handle;
                else
                    tracer.Trace() << "GapPeripheral::Event: Connection failed (error: 0x" << infra::hex << event.connect.status << ")";
                break;
            case BLE_GAP_EVENT_DISCONNECT:
                tracer.Trace() << "GapPeripheral::Event: Disconnected (reason: 0x" << infra::hex << event.disconnect.reason << ")";
                break;
            case BLE_GAP_EVENT_CONN_UPDATE:
                tracer.Trace() << "GapPeripheral::Event: Connection parameters update";
                if (event.conn_update.status != 0)
                    tracer.Continue() << " (failed: 0x" << infra::hex << event.conn_update.status << ")";
                else
                {
                    auto desc = GetConnectionDescriptorOrAbort(event.conn_update.conn_handle);
                    ::TraceConnectionDescriptor(tracer, desc, event.conn_update.conn_handle);
                }
                break;
#ifdef BLE_GAP_EVENT_PAIRING_COMPLETE
            case BLE_GAP_EVENT_PAIRING_COMPLETE:
                tracer.Trace() << "GapPeripheral::Event: Pairing complete";
                if (event.pairing_complete.status != 0)
                    tracer.Continue() << " (failed: 0x" << infra::hex << event.pairing_complete.status << ")";
                else
                {
                    auto desc = GetConnectionDescriptorOrAbort(event.pairing_complete.conn_handle);
                    auto peerIdAddress = ToMacAddress(desc.peer_id_addr);
                    tracer.Trace() << "\tConnection handle   : " << infra::hex << event.pairing_complete.conn_handle;
                    tracer.Trace() << "\tPeer ID Addr        : " << infra::AsLittleEndianMacAddress(peerIdAddress);
                    ::TraceConnectionDescriptor(tracer, desc, event.pairing_complete.conn_handle);
                }
                break;
#endif
            case BLE_GAP_EVENT_ADV_COMPLETE:
                tracer.Trace() << "GapPeripheral::Event: Advertising complete (reason: " << event.adv_complete.reason << ")";
                break;
            case BLE_GAP_EVENT_ENC_CHANGE:
            {
                if (event.enc_change.status == 0)
                    tracer.Trace() << "GapPeripheral::Event: Encryption state"
                                   << " changed successfully";
                else
                    tracer.Trace() << "GapPeripheral::Event: Encryption state"
                                   << " change failed (error: 0x" << infra::hex << event.enc_change.status << ")";
                break;
            }
            case BLE_GAP_EVENT_PASSKEY_ACTION:
                tracer.Trace() << "GapPeripheral::Event: Passkey action " << event.passkey.params.action;
                if (event.passkey.params.action == BLE_SM_IOACT_NUMCMP)
                    tracer.Continue() << " (numeric comparison: " << event.passkey.params.numcmp << ")";
                break;
            case BLE_GAP_EVENT_NOTIFY_RX:
                tracer.Trace() << "GapPeripheral::Event: Notif RX [" << event.notify_rx.attr_handle << "]";
                break;
            case BLE_GAP_EVENT_NOTIFY_TX:
                tracer.Trace() << "GapPeripheral::Event: Notif TX [" << event.notify_tx.attr_handle << "]";
                if (event.notify_tx.status != 0)
                    tracer.Continue() << " (failed: 0x" << infra::hex << event.notify_tx.status << ")";
                break;
            case BLE_GAP_EVENT_SUBSCRIBE:
                tracer.Trace() << "GapPeripheral::Event: Subscription event [" << event.subscribe.attr_handle << "] (reason: " << event.subscribe.reason << ")";
                break;
            case BLE_GAP_EVENT_MTU:
                tracer.Trace() << "GapPeripheral::Event: MTU updated (mtu: " << event.mtu.value << ")";
                break;
            case BLE_GAP_EVENT_REPEAT_PAIRING:
                tracer.Trace() << "GapPeripheral::Event: Repeat pairing";
                break;
            default:
                tracer.Trace() << "GapPeripheral::Event: Unhandled " << event.type;
        }

        return GapPeripheralNimble::OnGapEvent(event);
    }

    void TracingGapPeripheralNimble::SetState(services::GapState state)
    {
        tracer.Trace() << "GapPeripheral::SetState, new state: " << state;
        GapPeripheralNimble::SetState(state);
    }

    void TracingGapPeripheralNimble::RemoveAllBonds()
    {
        tracer.Trace() << "GapPeripheral::Remove all bonds";
        GapPeripheralNimble::RemoveAllBonds();
    }

    void TracingGapPeripheralNimble::RemoveBondWithAddress(services::GapAddress gapAddress)
    {
        tracer.Trace() << "GapPeripheral::RemoveBondWithAddress, MAC address: "
                       << infra::AsLittleEndianMacAddress(gapAddress.address)
                       << ", type: "
                       << gapAddress.type;
        GapPeripheralNimble::RemoveBondWithAddress(gapAddress);
    }

    infra::MemoryRange<const services::Bond> TracingGapPeripheralNimble::GetBondList() const
    {
        auto bonds = GapPeripheralNimble::GetBondList();
        tracer.Trace() << "GapPeripheral::GetBondList called. Returned " << bonds.size() << " bonds";
        return bonds;
    }

    void TracingGapPeripheralNimble::Standby()
    {
        tracer.Trace() << "GapPeripheral::Standby";
        GapPeripheralNimble::Standby();
    }

    void TracingGapPeripheralNimble::AllowPairing(bool allow)
    {
        tracer.Trace() << "GapPeripheral::Allow pairing : " << allow;
        GapPeripheralNimble::AllowPairing(allow);
    }

    void TracingGapPeripheralNimble::OnBondNameRead(infra::BoundedConstString name)
    {
        if (name.empty())
            tracer.Trace() << "GapPeripheral::OnBondNameRead failed";
        else
            tracer.Trace() << "GapPeripheral::OnBondNameRead: " << name;
    }

    void TracingGapPeripheralNimble::OnNumericComparisonConfirmFailed(int errorCode)
    {
        tracer.Trace() << "GapPeripheral::OnNumericComparisonConfirmFailed: 0x" << infra::hex << errorCode;
        GapPeripheralNimble::OnNumericComparisonConfirmFailed(errorCode);
    }
}
