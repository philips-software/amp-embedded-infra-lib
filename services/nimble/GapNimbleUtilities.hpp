#ifndef SERVICES_GAP_NIMBLE_UTILITIES_HPP
#define SERVICES_GAP_NIMBLE_UTILITIES_HPP

#include "hal/interfaces/MacAddress.hpp"
#include "host/ble_gap.h"
#include "host/ble_uuid.h"
#include "infra/util/ByteRange.hpp"
#include "infra/util/LogAndAbort.hpp"
#include "infra/util/ReallyAssert.hpp"
#include "os/os_mbuf.h"
#include "services/ble/Att.hpp"
#include "services/ble/Gap.hpp"
#include <algorithm>
#include <cstdint>
#include <iterator>
#include <optional>
#include <variant>

namespace services
{
#ifdef BLE_GAP_EVENT_PAIRING_COMPLETE
    inline int PairingCompleteStatus(const ble_gap_event& event)
    {
        return event.pairing_complete.status;
    }

    inline uint16_t PairingCompleteConnectionHandle(const ble_gap_event& event)
    {
        return event.pairing_complete.conn_handle;
    }
#else
    inline int PairingCompleteStatus(const ble_gap_event& event)
    {
        return event.enc_change.status;
    }

    inline uint16_t PairingCompleteConnectionHandle(const ble_gap_event& event)
    {
        return event.enc_change.conn_handle;
    }
#endif

    bool IsMasterConnection(uint16_t handle);

    inline hal::MacAddress ToMacAddress(const ble_addr_t& bleAddress)
    {
        hal::MacAddress macAddress;
        std::copy(std::begin(bleAddress.val), std::end(bleAddress.val), macAddress.begin());
        return macAddress;
    }

    inline services::GapAddress ToGapAddress(const ble_addr_t& bleAddress)
    {
        services::GapDeviceAddressType addressType;
        switch (bleAddress.type)
        {
            case BLE_ADDR_PUBLIC:
            case BLE_ADDR_PUBLIC_ID:
                addressType = services::GapDeviceAddressType::publicAddress;
                break;
            case BLE_ADDR_RANDOM:
            case BLE_ADDR_RANDOM_ID:
                addressType = services::GapDeviceAddressType::randomAddress;
                break;
            default:
                LOG_AND_ABORT_ENUM(bleAddress.type);
        }

        return {
            ToMacAddress(bleAddress),
            addressType
        };
    }

    inline ble_addr_t ToNimBleAddress(hal::MacAddress macAddress, services::GapDeviceAddressType addressType)
    {
        ble_addr_t addr;
        switch (addressType)
        {
            case services::GapDeviceAddressType::publicAddress:
                addr.type = BLE_ADDR_PUBLIC;
                break;
            case services::GapDeviceAddressType::randomAddress:
                addr.type = BLE_ADDR_RANDOM;
                break;
            default:
                LOG_AND_ABORT_ENUM(addressType);
        }

        std::copy(macAddress.begin(), macAddress.end(), addr.val);
        return addr;
    }

    inline ble_addr_t ToNimBleAddress(services::GapAddress gapAddress)
    {
        return ToNimBleAddress(gapAddress.address, gapAddress.type);
    }

    inline services::AdvertisingReportType ToAdvertisingReportType(uint8_t eventType)
    {
        switch (eventType)
        {
            case BLE_HCI_ADV_RPT_EVTYPE_ADV_IND:
                return services::AdvertisingReportType::advInd;
            case BLE_HCI_ADV_RPT_EVTYPE_DIR_IND:
                return services::AdvertisingReportType::advDirectInd;
            case BLE_HCI_ADV_RPT_EVTYPE_SCAN_IND:
                return services::AdvertisingReportType::advScanInd;
            case BLE_HCI_ADV_RPT_EVTYPE_NONCONN_IND:
                return services::AdvertisingReportType::advNonconnInd;
            case BLE_HCI_ADV_RPT_EVTYPE_SCAN_RSP:
                return services::AdvertisingReportType::scanResponse;
            default:
                LOG_AND_ABORT_ENUM(eventType);
        }
    }

    inline services::GapDeviceAddressType ToAddressType(uint8_t nimbleType)
    {
        switch (nimbleType)
        {
            case BLE_ADDR_PUBLIC:
            case BLE_ADDR_PUBLIC_ID:
                return services::GapDeviceAddressType::publicAddress;
            case BLE_ADDR_RANDOM:
            case BLE_ADDR_RANDOM_ID:
                return services::GapDeviceAddressType::randomAddress;
            default:
                LOG_AND_ABORT_ENUM(nimbleType);
        }
    }

    inline uint8_t ResolveIdentityAddressType(uint8_t ownAddressType)
    {
        switch (ownAddressType)
        {
            case BLE_OWN_ADDR_PUBLIC:
            case BLE_OWN_ADDR_RPA_PUBLIC_DEFAULT:
                return BLE_ADDR_PUBLIC;
            case BLE_OWN_ADDR_RANDOM:
            case BLE_OWN_ADDR_RPA_RANDOM_DEFAULT:
                return BLE_ADDR_RANDOM;
            default:
                LOG_AND_ABORT_ENUM(ownAddressType);
        }
    }

    inline services::GapPairingObserver::PairingFailedReason ToPairingErrorType(int status)
    {
        int securityManagerStatus = 0;

        if (status > BLE_HS_ERR_SM_US_BASE && status < BLE_HS_ERR_SM_US_BASE + BLE_SM_ERR_MAX_PLUS_1)
            securityManagerStatus = status - BLE_HS_ERR_SM_US_BASE;
        else if (status > BLE_HS_ERR_SM_PEER_BASE && status < BLE_HS_ERR_SM_PEER_BASE + BLE_SM_ERR_MAX_PLUS_1)
            securityManagerStatus = status - BLE_HS_ERR_SM_PEER_BASE;
        else
            return services::GapPairingObserver::PairingFailedReason::unknown;

        switch (securityManagerStatus)
        {
            case BLE_SM_ERR_PASSKEY:
                return services::GapPairingObserver::PairingFailedReason::passkeyEntryFailed;
            case BLE_SM_ERR_AUTHREQ:
                return services::GapPairingObserver::PairingFailedReason::authenticationRequirementsNotMet;
            case BLE_SM_ERR_PAIR_NOT_SUPP:
                return services::GapPairingObserver::PairingFailedReason::pairingNotSupported;
            case BLE_SM_ERR_ENC_KEY_SZ:
                return services::GapPairingObserver::PairingFailedReason::insufficientEncryptionKeySize;
            case BLE_SM_ERR_NUMCMP:
            case BLE_SM_ERR_CONFIRM_MISMATCH:
                return services::GapPairingObserver::PairingFailedReason::numericComparisonFailed;
            default:
                return services::GapPairingObserver::PairingFailedReason::unknown;
        }
    }

    enum class SecureConnectionsEnforcement
    {
        notSupported,
        optional,
        mandatory
    };

    inline SecureConnectionsEnforcement ToSecureConnectionsEnforcement(services::GapPairing::SecurityLevel level)
    {
        if (level == services::GapPairing::SecurityLevel::level1)
            return SecureConnectionsEnforcement::notSupported;
        if (level == services::GapPairing::SecurityLevel::level4)
            return SecureConnectionsEnforcement::mandatory;

        return SecureConnectionsEnforcement::optional;
    }

    inline bool IsMITMRequested(services::GapPairing::SecurityLevel level)
    {
        return level == services::GapPairing::SecurityLevel::level3 ||
               level == services::GapPairing::SecurityLevel::level4;
    }

    inline infra::ByteRange ToByteRange(os_mbuf* om, os_mbuf** retainedBuffer = nullptr)
    {
        really_assert(om != nullptr);
        really_assert(om->om_data != nullptr);
        auto totalLength = OS_MBUF_PKTLEN(om);
        // Note: os_mbuf_pullup frees the chain and returns nullptr when the payload exceeds a single mbuf data buffer.
        // If this fails could use os_mbuf_copydata into an MTU-sized caller buffer instead which never allocates and always fits one ATT PDU.
        auto* contiguous = os_mbuf_pullup(om, totalLength);
        really_assert(contiguous != nullptr);
        if (retainedBuffer != nullptr)
            *retainedBuffer = contiguous;
        auto* start = OS_MBUF_DATA(contiguous, uint8_t*);
        return { start, start + totalLength };
    }

    inline ble_uuid_any_t ToNimbleUuid(const services::AttAttribute::Uuid& source)
    {
        ble_uuid_any_t destination;
        if (std::holds_alternative<services::AttAttribute::Uuid16>(source))
        {
            auto uuid16 = std::get<services::AttAttribute::Uuid16>(source);
            ble_uuid_init_from_buf(&destination, &uuid16, sizeof(services::AttAttribute::Uuid16));
        }
        else if (std::holds_alternative<services::AttAttribute::Uuid128>(source))
        {
            auto uuid128 = infra::MakeByteRange(std::get<services::AttAttribute::Uuid128>(source));
            ble_uuid_init_from_buf(&destination, uuid128.begin(), sizeof(services::AttAttribute::Uuid128));
        }
        else
            LOG_AND_ABORT("Unknown UUID type %d", static_cast<int>(source.index()));

        return destination;
    }

    ble_gap_conn_desc GetConnectionDescriptorOrAbort(uint16_t connHandle);
    std::optional<services::GapAddress> GetPeerAddressForConnectionSafe(uint16_t connectionHandle);
    bool IsPeerWithAddressConnected(const services::GapAddress& address);
    bool IsBondStoredInNimBle(const services::GapAddress& address);
}

#endif
