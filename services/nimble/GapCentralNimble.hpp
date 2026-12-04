#ifndef SERVICES_GAP_CENTRAL_NIMBLE_HPP
#define SERVICES_GAP_CENTRAL_NIMBLE_HPP

#include "infra/util/BoundedDeque.hpp"
#include "services/ble/Gap.hpp"
#include "services/nimble/GapNimble.hpp"

// clang-format off
#include <FreeRTOS.h>
#include "semphr.h"
// clang-format on

namespace services
{
    class GapCentralNimble
        : public services::GapCentral
        , public GapNimble
    {
    public:
        explicit GapCentralNimble(const GapNimble::Configuration& configuration);
        ~GapCentralNimble();

        // Implementation of GapCentral
        void Connect(hal::MacAddress macAddress, services::GapDeviceAddressType addressType, infra::Duration initiatingTimeout) override;
        void Standby() override;
        void SetIdentityAddress(services::GapAddress address) override;
        void StartDeviceDiscovery() override;
        std::optional<hal::MacAddress> ResolvePrivateAddress(hal::MacAddress address) const override;
        void SetPrivacyMode(bool enabled) override;
        void SetDeviceName(infra::BoundedConstString name) override;

        // Implementation of GapNimble
        int OnGapEvent(ble_gap_event& event) override;

    protected:
        services::GapState DetermineCurrentState() const override;

        // Implementation of GapNimble
        void HandleOnConnect(struct ble_gap_event* event) override;
        void HandleOnConnectFailed(struct ble_gap_event* event) override;
        void HandleOnDisconnect(struct ble_gap_event* event) override;

        virtual void HandleOnDeviceDiscovered(const services::GapAdvertisingReport& deviceDiscovered);
        virtual void HandleOnDiscoveredDeviceDropped();
        virtual void SetState(services::GapState state);

    private:
        void HandleOnPairingComplete(struct ble_gap_event& event);
        void HandleOnDeviceDiscovered(struct ble_gap_event& event);
        void HandleOnDiscoverComplete(struct ble_gap_event& event);

        infra::BoundedDeque<services::GapAdvertisingReport>::WithMaxSize<5> pendingDiscoveredDevices;
        StaticSemaphore_t semaphoreBuffer;
        SemaphoreHandle_t semaphore;
    };
}

#endif
