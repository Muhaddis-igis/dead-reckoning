#pragma once
// Chronological, append-only history of applied events.

#include "events/Event.h"
#include "simulation/OrderedLog.h"

#include <QJsonArray>
#include <memory>

namespace dr {

// One row of the history: the immutable event plus the text that described
// it at the moment it was applied.
// [CS-212: Flow control and composite data types] struct: a record of an event and its description
struct LogEntry {
    // [CS-212: Pointers] shared ownership of an immutable event
    std::shared_ptr<const Event> event;
    QString description;
};

class EventLogger {
public:
    void record(std::unique_ptr<Event> event, QString description);
    void clear() { m_entries.clear(); }

    std::size_t size() const { return m_entries.size(); }
    bool empty() const { return m_entries.empty(); }
    const LogEntry& entry(std::size_t index) const { return m_entries.at(index); }
    const Event& event(std::size_t index) const { return *m_entries.at(index).event; }
    const OrderedLog<LogEntry>& entries() const { return m_entries; }

    int countOf(EventType t) const;
    int nextSequence() const { return int(m_entries.size()) + 1; }

    QJsonArray toJson() const;

private:
    // [CS-212: Templates and container classes] the template instantiated with LogEntry
    OrderedLog<LogEntry> m_entries; // template container instantiated with LogEntry
};

} // namespace dr
