#pragma once
// Historical reconstruction by replay: copy the initial city, then apply the
// recorded events in order up to the chosen point. The log is only read,
// never modified, so investigating the past cannot corrupt the history.

#include "models/City.h"
#include "simulation/EventLogger.h"

namespace dr {

class Investigation {
public:
    Investigation(const City& initial, const EventLogger& log) : m_initial(initial), m_log(log) {}

    // Overloads: reconstruct after event #index (0-based, inclusive), or
    // after every event that happened at or before simulation time t.
    City reconstructAt(int index) const;
    // [CS-212: Function overloading and overriding] overloaded on int and SimTime
    City reconstructAt(const SimTime& t) const;

    // Index of the last event at or before t, or -1 if none.
    int lastIndexAt(const SimTime& t) const;

    // Replays everything: used to verify a loaded scenario.
    City replayAll() const { return reconstructAt(int(m_log.size()) - 1); }

private:
    // [CS-212: Composition] association: refers to the engine's data without owning it
    const City& m_initial;     // association (not owned)
    const EventLogger& m_log;  // association (not owned)
};

} // namespace dr
