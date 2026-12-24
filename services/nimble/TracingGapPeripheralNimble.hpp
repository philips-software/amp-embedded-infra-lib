#ifndef SERVICES_TRACING_GAP_PERIPHERAL_NIMBLE_HPP
#define SERVICES_TRACING_GAP_PERIPHERAL_NIMBLE_HPP

#include "services/nimble/GapPeripheralNimble.hpp"
#include "services/tracer/Tracer.hpp"
#include "services/tracer/TracerWithPrefix.hpp"

namespace services
{
    class TracingGapPeripheralNimble
        : public services::GapPeripheralNimble
    {
    public:
        TracingGapPeripheralNimble(const GapNimble::Configuration& configuration, services::Tracer& tracer);

        void Advertise(services::GapAdvertisementType type, AdvertisementIntervalMultiplier multiplier) override;
        void RemoveAllBonds() override;
        void RemoveBondWithAddress(services::GapAddress gapAddress) override;
        infra::MemoryRange<const services::Bond> GetBondList() const override;
        void Standby() override;
        void AllowPairing(bool allow) override;

        // Implementation of GapNimble
        int OnGapEvent(ble_gap_event& event) override;

    private:
        void SetState(services::GapState state) override;
        void OnBondNameRead(infra::BoundedConstString name) override;
        void OnNumericComparisonConfirmFailed(int errorCode) override;

        mutable services::TracerWithPrefix tracer;
    };
}

#endif
