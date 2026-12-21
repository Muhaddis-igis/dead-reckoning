#include "investigation/Investigation.h"

namespace dr {

// [CS-212: Objects as arguments and return values] builds a City object and returns it
City Investigation::reconstructAt(int index) const
{
    City city(m_initial); // 1. restore the initial state (deep copy)
    if (index < 0)
        return city;
    // 2. replay the recorded events in their original order
    // [CS-212: Advanced topics] lambda passed to a member function template
    m_log.entries().forEachUpTo(std::size_t(index) + 1,
                                [&city](const LogEntry& e) { e.event->apply(city); });
    return city; // 3. returned by value (moved)
}

City Investigation::reconstructAt(const SimTime& t) const
{
    return reconstructAt(lastIndexAt(t));
}

int Investigation::lastIndexAt(const SimTime& t) const
{
    int last = -1;
    // [CS-212: Flow control and composite data types] loop with an early break
    for (std::size_t i = 0; i < m_log.size(); ++i) {
        if (m_log.event(i).time() <= t)
            last = int(i);
        else
            break;
    }
    return last;
}

} // namespace dr
