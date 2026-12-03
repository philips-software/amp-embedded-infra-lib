#ifndef SERVICES_TRACING_GAP_CENTRAL_NIMBLE_HPP
#define SERVICES_TRACING_GAP_CENTRAL_NIMBLE_HPP

#include "services/nimble/GapCentralNimble.hpp"
#include "services/tracer/Tracer.hpp"
#include "services/tracer/TracerWithPrefix.hpp"

namespace services
{
    class TracingGapCentralNimble
        : public services::GapCentralNimble
    {
    public:
        TracingGapCentralNimble(const GapNimble::Configuration& configuration, services::Tracer& tracer);

        void Connect(hal::MacAddress macAddress, services::GapDeviceAddressType addressType, infra::Duration initiatingTimeout) override;
        void StartDeviceDiscovery() override;
        void Standby() override;
        void RemoveAllBonds() override;
        void RemoveBondWithAddress(services::GapAddress gapAddress) override;
        infra::MemoryRange<const services::Bond> GetBondList() const override;
        void AllowPairing(bool allow) override;
        void SetIdentityAddress(services::GapAddress address) override;
        void SetPrivacyMode(bool enabled) override;

        // Implementation of GapNimble
        int OnGapEvent(ble_gap_event& event) override;

    private:
        void SetState(services::GapState state) override;
        void HandleOnDeviceDiscovered(const services::GapAdvertisingReport& deviceDiscovered) override;
        void HandleOnDiscoveredDeviceDropped() override;
        void OnBondNameRead(infra::BoundedConstString name) override;
        void OnNumericComparisonConfirmFailed(int errorCode) override;

        mutable services::TracerWithPrefix tracer;
    };
}

#endif
