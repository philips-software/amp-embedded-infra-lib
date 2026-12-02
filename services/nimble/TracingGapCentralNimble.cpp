#include "services/nimble/TracingGapCentralNimble.hpp"
#include "infra/util/LogAndAbort.hpp"
#include "infra/util/ReallyAssert.hpp"
#include "services/nimble/GapCentralNimble.hpp"
#include "services/nimble/GapNimbleUtilities.hpp"
#include <chrono>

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
    TracingGapCentralNimble::TracingGapCentralNimble(const GapNimble::Configuration& configuration, services::Tracer& tracer)
        : GapCentralNimble(configuration)
        , tracer(tracer)
    {}

    int TracingGapCentralNimble::OnGapEvent(ble_gap_event& event)
    {
        // Note: For meaning of host error codes see: https://mynewt.apache.org/latest/network/ble_hs/ble_hs_return_codes.html
        switch (event.type)
        {
            case BLE_GAP_EVENT_CONNECT:
                if (event.connect.status == 0 && event.connect.conn_handle != BLE_HS_CONN_HANDLE_NONE)
                    tracer.Trace() << "GapCentral::Event: Connected, conn_handle: " << event.connect.conn_handle;
                else
                    tracer.Trace() << "GapCentral::Event: Connection failed (error: 0x" << infra::hex << event.connect.status << ")";
                break;
            case BLE_GAP_EVENT_DISCONNECT:
                tracer.Trace() << "GapCentral::Event: Disconnected (reason: 0x" << infra::hex << event.disconnect.reason << ")";
                break;
            case BLE_GAP_EVENT_CONN_UPDATE:
                tracer.Trace() << "GapCentral::Event: Connection parameters update";
                if (event.conn_update.status != 0)
                    tracer.Continue() << " (failed: 0x" << infra::hex << event.conn_update.status << ")";
                else
                {
                    auto desc = GetConnectionDescriptorOrAbort(event.conn_update.conn_handle);
                    ::TraceConnectionDescriptor(tracer, desc, event.conn_update.conn_handle);
                }
                break;
            case BLE_GAP_EVENT_IDENTITY_RESOLVED:
                tracer.Trace() << "GapCentral::Event: Identity resolved, addr: "
                               << infra::AsLittleEndianMacAddress(ToMacAddress(event.identity_resolved.peer_id_addr));
                break;
#ifdef BLE_GAP_EVENT_PAIRING_COMPLETE
            case BLE_GAP_EVENT_PAIRING_COMPLETE:
                tracer.Trace() << "GapCentral::Event: Pairing complete";
                if (event.pairing_complete.status != 0)
                    tracer.Continue() << " (failed: 0x" << infra::hex << event.pairing_complete.status << ")";
                else
                {
                    auto desc = GetConnectionDescriptorOrAbort(event.pairing_complete.conn_handle);
                    auto peerIdAddress = ToMacAddress(desc.peer_id_addr);
                    tracer.Trace() << "\tPeer ID Addr        : " << infra::AsLittleEndianMacAddress(peerIdAddress);
                    ::TraceConnectionDescriptor(tracer, desc, event.pairing_complete.conn_handle);
                }
                break;
#endif
            case BLE_GAP_EVENT_ENC_CHANGE:
            {
                if (event.enc_change.status == 0)
                    tracer.Trace() << "GapCentral::Event: Encryption state" << " changed successfully";
                else
                    tracer.Trace() << "GapCentral::Event: Encryption state" << " change failed (error: 0x" << infra::hex << event.enc_change.status << ")";
                break;
            }
            case BLE_GAP_EVENT_NOTIFY_RX:
                tracer.Trace() << "GapCentral::Event: Notif RX [" << event.notify_rx.attr_handle << "]";
                break;
            case BLE_GAP_EVENT_NOTIFY_TX:
                tracer.Trace() << "GapCentral::Event: Notif TX [" << event.notify_tx.attr_handle << "]";
                if (event.notify_tx.status != 0)
                    tracer.Continue() << " (failed: 0x" << infra::hex << event.notify_tx.status << ")";
                break;
            case BLE_GAP_EVENT_SUBSCRIBE:
                tracer.Trace() << "GapCentral::Event: Subscription event [" << event.subscribe.attr_handle << "] (reason: " << event.subscribe.reason << ")";
                break;
            case BLE_GAP_EVENT_MTU:
                tracer.Trace() << "GapCentral::Event: MTU updated (mtu: " << event.mtu.value << ")";
                break;
            case BLE_GAP_EVENT_REPEAT_PAIRING:
                tracer.Trace() << "GapCentral::Event: Repeat pairing";
                break;
            case BLE_GAP_EVENT_DISC:
                // Traced in HandleOnDeviceDiscovered or HandleOnDiscoveredDeviceDropped
                break;
            case BLE_GAP_EVENT_DISC_COMPLETE:
                tracer.Trace() << "GapCentral::Event: Discovery complete (reason: 0x" << infra::hex << event.disc_complete.reason << ")";
                break;
            default:
                tracer.Trace() << "GapCentral::Event: Unhandled " << event.type;
        }

        return GapCentralNimble::OnGapEvent(event);
    }

    void TracingGapCentralNimble::SetState(services::GapState state)
    {
        tracer.Trace() << "GapCentral::SetState, new state: " << state;
        GapCentralNimble::SetState(state);
    }

    void TracingGapCentralNimble::HandleOnDeviceDiscovered(const services::GapAdvertisingReport& deviceDiscovered)
    {
        tracer.Trace() << "GapCentral::DeviceDiscovered [address: "
                       << infra::AsLittleEndianMacAddress(deviceDiscovered.gapAddress.address)
                       << ", type: "
                       << deviceDiscovered.gapAddress.type
                       << ", rssi: "
                       << deviceDiscovered.rssi
                       << ", report type: "
                       << deviceDiscovered.reportType
                       << ", data: ["
                       << infra::AsHex(deviceDiscovered.data.range())
                       << "]]";
        GapCentralNimble::HandleOnDeviceDiscovered(deviceDiscovered);
    }

    void TracingGapCentralNimble::HandleOnDiscoveredDeviceDropped()
    {
        tracer.Trace() << "GapCentral::DeviceDiscovered: Queue full, dropping report";
        GapCentralNimble::HandleOnDiscoveredDeviceDropped();
    }

    void TracingGapCentralNimble::Connect(hal::MacAddress macAddress, services::GapDeviceAddressType addressType, infra::Duration initiatingTimeout)
    {
        tracer.Trace() << "GapCentral::Connect, MAC address: "
                       << infra::AsLittleEndianMacAddress(macAddress)
                       << ", type: "
                       << addressType
                       << ", initiating timeout (ms): "
                       << std::chrono::duration_cast<std::chrono::milliseconds>(initiatingTimeout).count();
        GapCentralNimble::Connect(macAddress, addressType, initiatingTimeout);
    }

    void TracingGapCentralNimble::StartDeviceDiscovery()
    {
        tracer.Trace() << "GapCentral::StartDeviceDiscovery";
        GapCentralNimble::StartDeviceDiscovery();
    }

    void TracingGapCentralNimble::Standby()
    {
        tracer.Trace() << "GapCentral::Standby";
        GapCentralNimble::Standby();
    }

    void TracingGapCentralNimble::RemoveAllBonds()
    {
        tracer.Trace() << "GapCentral::Remove all bonds";
        GapCentralNimble::RemoveAllBonds();
    }

    void TracingGapCentralNimble::RemoveBondWithAddress(services::GapAddress gapAddress)
    {
        tracer.Trace() << "GapCentral::RemoveBondWithAddress, MAC address: "
                       << infra::AsLittleEndianMacAddress(gapAddress.address)
                       << ", type: "
                       << gapAddress.type;
        GapCentralNimble::RemoveBondWithAddress(gapAddress);
    }

    infra::MemoryRange<const services::Bond> TracingGapCentralNimble::GetBondList() const
    {
        auto bonds = GapCentralNimble::GetBondList();
        tracer.Trace() << "GapCentral::GetBondList called. Returned " << bonds.size() << " bonds";
        return bonds;
    }

    void TracingGapCentralNimble::AllowPairing(bool allow)
    {
        tracer.Trace() << "GapCentral::Allow pairing : " << allow;
        GapCentralNimble::AllowPairing(allow);
    }

    void TracingGapCentralNimble::SetIdentityAddress(services::GapAddress address)
    {
        tracer.Trace() << "GapCentral::SetIdentityAddress";
        GapCentralNimble::SetIdentityAddress(address);
    }

    void TracingGapCentralNimble::SetPrivacyMode(bool enabled)
    {
        tracer.Trace() << "GapCentral::SetPrivacyMode: " << enabled;
        GapCentralNimble::SetPrivacyMode(enabled);
    }

    void TracingGapCentralNimble::OnBondNameRead(infra::BoundedConstString name)
    {
        if (name.empty())
            tracer.Trace() << "GapCentral::OnBondNameRead failed";
        else
            tracer.Trace() << "GapCentral::OnBondNameRead: " << name;
    }

    void TracingGapCentralNimble::OnNumericComparisonConfirmFailed(int errorCode)
    {
        tracer.Trace() << "GapCentral::OnNumericComparisonConfirmFailed: 0x" << infra::hex << errorCode;
        GapCentralNimble::OnNumericComparisonConfirmFailed(errorCode);
    }
}
