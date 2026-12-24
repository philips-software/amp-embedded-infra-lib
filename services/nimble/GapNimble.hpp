#ifndef SERVICES_GAP_NIMBLE_HPP
#define SERVICES_GAP_NIMBLE_HPP

#include "host/ble_gap.h"
#include "infra/util/BoundedString.hpp"
#include "infra/util/BoundedVector.hpp"
#include "services/ble/BondStorageInteractor.hpp"
#include "services/ble/Gap.hpp"
#include "services/ble/StateGuard.hpp"
#include "services/nimble/GapDeviceNameReader.hpp"
#include "services/nimble/GapEventObserver.hpp"

// clang-format off
#include <FreeRTOS.h>
#include "semphr.h"
// clang-format on

namespace services
{
    class GapNimble
        : public GapEventSource
        , public services::GapBonding
        , public services::GapPairing
        , protected services::StateGuard
    {
    public:
        static constexpr std::size_t maxDeviceNameLength = MYNEWT_VAL(BLE_SVC_GAP_DEVICE_NAME_MAX_LENGTH);

        // Ensure that the bond storage interactor does not exceed half of the maximum number of bonds allowed by the BLE store.
        // And MINUS ONE to ensure the edge case is never reached where the SDK removes the oldest bond automatically.
        static constexpr uint32_t MaxBondsPerRole = ((MYNEWT_VAL_BLE_STORE_MAX_BONDS / 2) - 1);

        struct Configuration
        {
            infra::BoundedConstString::WithStorage<maxDeviceNameLength> deviceName;
            services::BondStorageInteractor& bondStorageInteractor;
            GapDeviceNameReader& gapDeviceNameReader;
        };

        explicit GapNimble(const Configuration& configuration);

        // Implementation of GapPairing
        void PairAndBond() override;
        void AllowPairing(bool allow) override;
        void SetSecurityMode(SecurityMode mode, SecurityLevel level) override;
        void SetIoCapabilities(IoCapabilities caps) override;
        void AuthenticateWithPasskey(uint32_t passkey) override;
        void NumericComparisonConfirm(bool accept) override;
        void GenerateOutOfBandData() override;
        void SetOutOfBandData(const services::GapOutOfBandData& outOfBandData) override;

        // Implementation of GapBonding
        void RemoveAllBonds() override;
        void RemoveBondWithAddress(services::GapAddress gapAddress) override;
        std::size_t GetMaxNumberOfBonds() const override;
        std::size_t GetNumberOfBonds() const override;
        bool IsDeviceBonded(hal::MacAddress address, services::GapDeviceAddressType addressType) const override;
        infra::MemoryRange<const services::Bond> GetBondList() const override;
        bool IsBondListPersisted() const override;

        void UsePrivateAddress(bool enable);
        infra::BoundedConstString GetDeviceName() const;
        uint16_t GetConnectionHandle() const;

        virtual int OnGapEvent(ble_gap_event& event);

    protected:
        std::array<StaticSemaphore_t, 1> semaphoreBuffers{};

        struct Context
        {
            uint16_t connectionHandle = BLE_HS_CONN_HANDLE_NONE;
            uint8_t ownAddressType = BLE_OWN_ADDR_PUBLIC;
            services::GapAddress peerIdentityAddress;                   // Needs guard with semaphore
            std::optional<services::GapAddress> pendingRepeatedPairing; // Needs guard with semaphore
            SemaphoreHandle_t semaphore;
        };

        Context context;

        static int GapEventCbForwarder(struct ble_gap_event* event, void* arg);
        services::GapAddress RetrieveDeviceAddress() const;
        services::BondStorageInteractor& GetBondStorageInteractor();
        void AddBondedDevicesToWhitelist();
        bool AddNewBondToStorageIfNeeded(const services::GapAddress& gapAddress);
        bool HasBondFor(const services::GapAddress& address);
        void UpdateNrBonds();
        void UpdateBondName();

        uint8_t GetOwnAddressType() const;

        services::GapState DetermineCurrentState() const override;
        bool IsPairingAllowed() const;

        virtual void HandleOnConnect(ble_gap_event* event);
        virtual void HandleOnConnectFailed(ble_gap_event* event) = 0;
        virtual void HandleOnDisconnect(ble_gap_event* event);

        virtual void OnBondNameRead(infra::BoundedConstString name)
        {}

        virtual void OnNumericComparisonConfirmFailed(int errorCode)
        {}

        void SetDeviceName(infra::BoundedConstString name);

    private:
        int HandleOnRepeatPairing(ble_gap_event* event);
        void HandleOnPairingCompleteEvent(ble_gap_event* event);
        void HandleEncryptionChangeEvent(ble_gap_event* event);
        void HandlePasskeyActionEvent(ble_gap_event* event);

    private:
        GapDeviceNameReader& gapDeviceNameReader;
        services::BondStorageInteractor& bondStorageInteractor;
        mutable infra::BoundedVector<services::Bond>::WithMaxSize<MaxBondsPerRole> bondList;
        bool allowPairing = true;
    };
}

#endif
