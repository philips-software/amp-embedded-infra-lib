#ifndef SERVICES_GAP_PERIPHERAL_NIMBLE_HPP
#define SERVICES_GAP_PERIPHERAL_NIMBLE_HPP

#include "services/nimble/GapNimble.hpp"

namespace services
{
    class GapPeripheralNimble
        : public services::GapPeripheral
        , public GapNimble
    {
    public:
        explicit GapPeripheralNimble(const GapNimble::Configuration& configuration);

        // Implementation of GapPeripheral
        services::GapAddress GetAdvertisingAddress() const override;
        services::GapAddress GetIdentityAddress() const override;
        void SetIdentityAddress(services::GapAddress address) override;
        void SetAdvertisementData(infra::ConstByteRange data) override;
        infra::ConstByteRange GetAdvertisementData() const override;
        void SetScanResponseData(infra::ConstByteRange data) override;
        infra::ConstByteRange GetScanResponseData() const override;
        void Advertise(services::GapAdvertisementType type, AdvertisementIntervalMultiplier multiplier) override;
        void Standby() override;
        void SetConnectionParameters(const services::GapConnectionParameters& connParam) override;
        void SetDeviceName(infra::BoundedConstString name) override;

        // Implementation of GapNimble
        int OnGapEvent(ble_gap_event& event) override;

    protected:
        // Implementation of GapNimble
        void HandleOnConnect(struct ble_gap_event* event) override;
        void HandleOnConnectFailed(struct ble_gap_event* event) override;
        void HandleOnDisconnect(struct ble_gap_event* event) override;
        virtual void SetState(services::GapState newState);
        services::GapState DetermineCurrentState() const override;

    private:
        void HandleOnAdvertisingComplete(struct ble_gap_event& event);
        void HandleOnPairingComplete(struct ble_gap_event& event);
        void UpdateAdvertisementData();
        void UpdateScanResponseData();

        infra::BoundedVector<uint8_t>::WithMaxSize<maxAdvertisementDataSize> advertisementData;
        infra::BoundedVector<uint8_t>::WithMaxSize<maxScanResponseDataSize> scanResponseData;
    };
}

#endif
