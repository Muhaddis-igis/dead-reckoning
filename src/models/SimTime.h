#pragma once
// Simulation clock value: whole minutes since the start of day 1.
// Value class with overloaded arithmetic/comparison operators and a static
// member holding the scenario start time.

#include <QString>

namespace dr {

class SimTime {
public:
    constexpr SimTime() = default;
    constexpr explicit SimTime(int totalMinutes) : m_minutes(totalMinutes < 0 ? 0 : totalMinutes) {}
    constexpr SimTime(int hours, int minutes) : SimTime(hours * 60 + minutes) {}

    constexpr int totalMinutes() const { return m_minutes; }
    constexpr int day() const { return m_minutes / (24 * 60) + 1; }
    constexpr int hour() const { return (m_minutes / 60) % 24; }
    constexpr int minute() const { return m_minutes % 60; }

    QString toString() const; // "08:15"
    QString toLongString() const; // "Day 1, 08:15"

    // [CS-212: Operator overloading] arithmetic, increment and comparison operators for the clock
    SimTime operator+(int minutes) const { return SimTime(m_minutes + minutes); }
    SimTime& operator+=(int minutes)
    {
        m_minutes += minutes;
        return *this;
    }
    SimTime& operator++() // prefix: advance one minute
    {
        ++m_minutes;
        return *this;
    }
    SimTime operator++(int) // postfix
    {
        SimTime before = *this;
        ++m_minutes;
        return before;
    }
    int operator-(const SimTime& o) const { return m_minutes - o.m_minutes; }

    friend bool operator==(const SimTime& a, const SimTime& b) { return a.m_minutes == b.m_minutes; }
    friend bool operator!=(const SimTime& a, const SimTime& b) { return !(a == b); }
    friend bool operator<(const SimTime& a, const SimTime& b) { return a.m_minutes < b.m_minutes; }
    friend bool operator<=(const SimTime& a, const SimTime& b) { return a.m_minutes <= b.m_minutes; }

    // Every new scenario starts at this time (static class member).
    // [CS-212: const, this and static] static constant member
    static const SimTime ScenarioStart;

private:
    int m_minutes = 0;
};

} // namespace dr
