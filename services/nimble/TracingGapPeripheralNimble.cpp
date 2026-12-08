#include "services/nimble/TracingGapPeripheralNimble.hpp"
#include "services/nimble/GapNimbleUtilities.hpp"
#include "services/nimble/TracingGapNimble.hpp"

namespace services
{
    TracingGapPeripheralNimble::TracingGapPeripheralNimble(const GapNimble::Configuration& configuration, services::Tracer& tracer)
        : GapPeripheralNimble(configuration)
        , tracer{ "GapPeripheral::", tracer }
    {}

    void TracingGapPeripheralNimble::Advertise(services::GapAdvertisementType type, AdvertisementIntervalMultiplier multiplier)
    {
        tracer.Trace() << "Advertise, type: "
                       << static_cast<int>(type)
                       << ", interval multiplier: "
                       << static_cast<int>(multiplier);
        GapPeripheralNimble::Advertise(type, multiplier);
    }

    int TracingGapPeripheralNimble::OnGapEvent(ble_gap_event& event)
    {
        switch (event.type)
        {
            case BLE_GAP_EVENT_ADV_COMPLETE:
                tracer.Trace() << "Event: Advertising complete (reason: " << event.adv_complete.reason << ")";
                break;
            case BLE_GAP_EVENT_PASSKEY_ACTION:
                tracer.Trace() << "Event: Passkey action " << event.passkey.params.action;
                if (event.passkey.params.action == BLE_SM_IOACT_NUMCMP)
                    tracer.Continue() << " (numeric comparison: " << event.passkey.params.numcmp << ")";
                break;
            default:
                TraceGapEvent(tracer, event);
        }

        return GapPeripheralNimble::OnGapEvent(event);
    }

    void TracingGapPeripheralNimble::SetState(services::GapState state)
    {
        tracer.Trace() << "SetState, new state: " << state;
        GapPeripheralNimble::SetState(state);
    }

    void TracingGapPeripheralNimble::RemoveAllBonds()
    {
        tracer.Trace() << "Remove all bonds";
        GapPeripheralNimble::RemoveAllBonds();
    }

    void TracingGapPeripheralNimble::RemoveBondWithAddress(services::GapAddress gapAddress)
    {
        tracer.Trace() << "RemoveBondWithAddress, MAC address: "
                       << infra::AsLittleEndianMacAddress(gapAddress.address)
                       << ", type: "
                       << gapAddress.type;
        GapPeripheralNimble::RemoveBondWithAddress(gapAddress);
    }

    infra::MemoryRange<const services::Bond> TracingGapPeripheralNimble::GetBondList() const
    {
        auto bonds = GapPeripheralNimble::GetBondList();
        tracer.Trace() << "GetBondList called. Returned " << bonds.size() << " bonds";
        return bonds;
    }

    void TracingGapPeripheralNimble::Standby()
    {
        tracer.Trace() << "Standby";
        GapPeripheralNimble::Standby();
    }

    void TracingGapPeripheralNimble::AllowPairing(bool allow)
    {
        tracer.Trace() << "Allow pairing : " << allow;
        GapPeripheralNimble::AllowPairing(allow);
    }

    void TracingGapPeripheralNimble::OnBondNameRead(infra::BoundedConstString name)
    {
        if (name.empty())
            tracer.Trace() << "OnBondNameRead failed";
        else
            tracer.Trace() << "OnBondNameRead: " << name;
    }

    void TracingGapPeripheralNimble::OnNumericComparisonConfirmFailed(int errorCode)
    {
        tracer.Trace() << "OnNumericComparisonConfirmFailed: 0x" << infra::hex << errorCode;
        GapPeripheralNimble::OnNumericComparisonConfirmFailed(errorCode);
    }
}
