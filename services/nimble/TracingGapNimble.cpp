#include "services/nimble/TracingGapNimble.hpp"
#include "services/nimble/GapNimbleUtilities.hpp"

namespace
{
    void TraceConnectionDescriptor(services::Tracer& tracer, const ble_gap_conn_desc& desc, uint16_t connHandle)
    {
        tracer.Continue() << infra::endl
                          << "\tConnection handle   : " << infra::hex << connHandle;
        tracer.Continue() << infra::endl
                          << "\tConnection interval : " << desc.conn_itvl;
        tracer.Continue() << infra::endl
                          << "\tConnection latency  : " << desc.conn_latency;
        tracer.Continue() << infra::endl
                          << "\tSupervision timeout : " << desc.supervision_timeout;
    }
}

namespace services
{
    void TraceGapEvent(services::Tracer& tracer, const ble_gap_event& event)
    {
        // Note: For meaning of host error codes see: https://mynewt.apache.org/latest/network/ble_hs/ble_hs_return_codes.html
        switch (event.type)
        {
            case BLE_GAP_EVENT_CONNECT:
                if (event.connect.status == 0 && event.connect.conn_handle != BLE_HS_CONN_HANDLE_NONE)
                    tracer.Trace() << "Event: Connected, conn_handle: " << event.connect.conn_handle;
                else
                    tracer.Trace() << "Event: Connection failed (error: 0x" << infra::hex << event.connect.status << ")";
                break;
            case BLE_GAP_EVENT_DISCONNECT:
                tracer.Trace() << "Event: Disconnected (reason: 0x" << infra::hex << event.disconnect.reason << ")";
                break;
            case BLE_GAP_EVENT_CONN_UPDATE:
                tracer.Trace() << "Event: Connection parameters update";
                if (event.conn_update.status != 0)
                    tracer.Continue() << " (failed: 0x" << infra::hex << event.conn_update.status << ")";
                else
                {
                    auto desc = GetConnectionDescriptorOrAbort(event.conn_update.conn_handle);
                    TraceConnectionDescriptor(tracer, desc, event.conn_update.conn_handle);
                }
                break;
#ifdef BLE_GAP_EVENT_PAIRING_COMPLETE
            case BLE_GAP_EVENT_PAIRING_COMPLETE:
                tracer.Trace() << "Event: Pairing complete";
                if (event.pairing_complete.status != 0)
                    tracer.Continue() << " (failed: 0x" << infra::hex << event.pairing_complete.status << ")";
                else
                {
                    auto desc = GetConnectionDescriptorOrAbort(event.pairing_complete.conn_handle);
                    tracer.Continue() << infra::endl
                                      << "\tPeer ID Addr        : " << infra::AsLittleEndianMacAddress(ToMacAddress(desc.peer_id_addr));
                    TraceConnectionDescriptor(tracer, desc, event.pairing_complete.conn_handle);
                }
                break;
#endif
            case BLE_GAP_EVENT_ENC_CHANGE:
                if (event.enc_change.status == 0)
                    tracer.Trace() << "Event: Encryption state changed successfully";
                else
                    tracer.Trace() << "Event: Encryption state change failed (error: 0x" << infra::hex << event.enc_change.status << ")";
                break;
            case BLE_GAP_EVENT_NOTIFY_RX:
                tracer.Trace() << "Event: Notif RX [" << event.notify_rx.attr_handle << "]";
                break;
            case BLE_GAP_EVENT_NOTIFY_TX:
                tracer.Trace() << "Event: Notif TX [" << event.notify_tx.attr_handle << "]";
                if (event.notify_tx.status != 0)
                    tracer.Continue() << " (failed: 0x" << infra::hex << event.notify_tx.status << ")";
                break;
            case BLE_GAP_EVENT_SUBSCRIBE:
                tracer.Trace() << "Event: Subscription event [" << event.subscribe.attr_handle << "] (reason: " << event.subscribe.reason << ")";
                break;
            case BLE_GAP_EVENT_MTU:
                tracer.Trace() << "Event: MTU updated (mtu: " << event.mtu.value << ")";
                break;
            case BLE_GAP_EVENT_REPEAT_PAIRING:
                tracer.Trace() << "Event: Repeat pairing";
                break;
            default:
                tracer.Trace() << "Event: Unhandled " << event.type;
        }
    }
}
