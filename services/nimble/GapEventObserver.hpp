#ifndef SERVICES_GAP_EVENT_OBSERVER_HPP
#define SERVICES_GAP_EVENT_OBSERVER_HPP

#include "host/ble_gap.h"
#include "infra/util/Observer.hpp"

namespace services
{
    class GapEventSource;

    class GapEventSink
        : public infra::Observer<GapEventSink, GapEventSource>
    {
    public:
        using infra::Observer<GapEventSink, GapEventSource>::Observer;

        virtual void OnGapEvent(ble_gap_event& event) = 0;
    };

    class GapEventSource
        : public infra::Subject<GapEventSink>
    {};
}

#endif // SERVICES_GAP_EVENT_OBSERVER_HPP
