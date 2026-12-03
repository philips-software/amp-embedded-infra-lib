#include "services/nimble/TracingGapCentralNimble.hpp"
#include "infra/util/LogAndAbort.hpp"
#include "services/nimble/GapCentralNimble.hpp"
#include "services/nimble/GapNimbleUtilities.hpp"
#include "services/nimble/TracingGapNimble.hpp"
#include <chrono>

namespace services
{
    TracingGapCentralNimble::TracingGapCentralNimble(const GapNimble::Configuration& configuration, services::Tracer& tracer)
        : GapCentralNimble(configuration)
        , tracer{ "GapCentral::", tracer }
    {}

    int TracingGapCentralNimble::OnGapEvent(ble_gap_event& event)
    {
        switch (event.type)
        {
            case BLE_GAP_EVENT_IDENTITY_RESOLVED:
                tracer.Trace() << "Event: Identity resolved, addr: "
                               << infra::AsLittleEndianMacAddress(ToMacAddress(event.identity_resolved.peer_id_addr));
                break;
            case BLE_GAP_EVENT_DISC:
                // Traced in HandleOnDeviceDiscovered or HandleOnDiscoveredDeviceDropped
                break;
            case BLE_GAP_EVENT_DISC_COMPLETE:
                tracer.Trace() << "Event: Discovery complete (reason: 0x" << infra::hex << event.disc_complete.reason << ")";
                break;
            default:
                TraceGapEvent(tracer, event);
        }

        return GapCentralNimble::OnGapEvent(event);
    }

    void TracingGapCentralNimble::SetState(services::GapState state)
    {
        tracer.Trace() << "SetState, new state: " << state;
        GapCentralNimble::SetState(state);
    }

    void TracingGapCentralNimble::HandleOnDeviceDiscovered(const services::GapAdvertisingReport& deviceDiscovered)
    {
        tracer.Trace() << "DeviceDiscovered [address: "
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
        tracer.Trace() << "DeviceDiscovered: Queue full, dropping report";
        GapCentralNimble::HandleOnDiscoveredDeviceDropped();
    }

    void TracingGapCentralNimble::Connect(hal::MacAddress macAddress, services::GapDeviceAddressType addressType, infra::Duration initiatingTimeout)
    {
        tracer.Trace() << "Connect, MAC address: "
                       << infra::AsLittleEndianMacAddress(macAddress)
                       << ", type: "
                       << addressType
                       << ", initiating timeout (ms): "
                       << std::chrono::duration_cast<std::chrono::milliseconds>(initiatingTimeout).count();
        GapCentralNimble::Connect(macAddress, addressType, initiatingTimeout);
    }

    void TracingGapCentralNimble::StartDeviceDiscovery()
    {
        tracer.Trace() << "StartDeviceDiscovery";
        GapCentralNimble::StartDeviceDiscovery();
    }

    void TracingGapCentralNimble::Standby()
    {
        tracer.Trace() << "Standby";
        GapCentralNimble::Standby();
    }

    void TracingGapCentralNimble::RemoveAllBonds()
    {
        tracer.Trace() << "Remove all bonds";
        GapCentralNimble::RemoveAllBonds();
    }

    void TracingGapCentralNimble::RemoveBondWithAddress(services::GapAddress gapAddress)
    {
        tracer.Trace() << "RemoveBondWithAddress, MAC address: "
                       << infra::AsLittleEndianMacAddress(gapAddress.address)
                       << ", type: "
                       << gapAddress.type;
        GapCentralNimble::RemoveBondWithAddress(gapAddress);
    }

    infra::MemoryRange<const services::Bond> TracingGapCentralNimble::GetBondList() const
    {
        auto bonds = GapCentralNimble::GetBondList();
        tracer.Trace() << "GetBondList called. Returned " << bonds.size() << " bonds";
        return bonds;
    }

    void TracingGapCentralNimble::AllowPairing(bool allow)
    {
        tracer.Trace() << "Allow pairing : " << allow;
        GapCentralNimble::AllowPairing(allow);
    }

    void TracingGapCentralNimble::SetIdentityAddress(services::GapAddress address)
    {
        tracer.Trace() << "SetIdentityAddress";
        GapCentralNimble::SetIdentityAddress(address);
    }

    void TracingGapCentralNimble::SetPrivacyMode(bool enabled)
    {
        tracer.Trace() << "SetPrivacyMode: " << enabled;
        GapCentralNimble::SetPrivacyMode(enabled);
    }

    void TracingGapCentralNimble::OnBondNameRead(infra::BoundedConstString name)
    {
        if (name.empty())
            tracer.Trace() << "OnBondNameRead failed";
        else
            tracer.Trace() << "OnBondNameRead: " << name;
    }

    void TracingGapCentralNimble::OnNumericComparisonConfirmFailed(int errorCode)
    {
        tracer.Trace() << "OnNumericComparisonConfirmFailed: 0x" << infra::hex << errorCode;
        GapCentralNimble::OnNumericComparisonConfirmFailed(errorCode);
    }
}
