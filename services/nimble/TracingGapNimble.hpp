#ifndef SERVICES_TRACING_GAP_NIMBLE_HPP
#define SERVICES_TRACING_GAP_NIMBLE_HPP

#include "host/ble_gap.h"
#include "services/tracer/Tracer.hpp"

namespace services
{
    void TraceGapEvent(services::Tracer& tracer, const ble_gap_event& event);
}

#endif
