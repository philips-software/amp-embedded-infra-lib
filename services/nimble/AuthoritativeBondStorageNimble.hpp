#ifndef SERVICES_AUTHORITATIVE_BOND_STORAGE_NIMBLE_HPP
#define SERVICES_AUTHORITATIVE_BOND_STORAGE_NIMBLE_HPP

#include "services/ble/BondStorageSynchronizer.hpp"

namespace services
{
    class AuthoritativeBondStorageNimble
        : public services::AuthoritativeBondStorage
    {
    public:
        explicit AuthoritativeBondStorageNimble();

        // Implementation of EnrichedBondStorage
        void BondStorageSynchronizerCreated(services::BondStorageSynchronizer& manager) override;
        void RemoveBond(const services::GapAddress& address) override;
        void RemoveAllBonds() override;
        void RemoveBondIf(const infra::Function<bool(const services::GapAddress&)>& onAddress) override;
        uint32_t GetNumberOfBonds() const override;
        uint32_t GetMaxNumberOfBonds() const override;
        bool IsBondStored(const services::GapAddress& address) const override;
        void IterateBondedDevices(const infra::Function<void(const services::GapAddress&)>& onBond) override;
    };
}

#endif // SERVICES_AUTHORITATIVE_BOND_STORAGE_NIMBLE_HPP
