#include "simulation/EventLogger.h"
#include "models/Exceptions.h"

namespace dr {

void EventLogger::record(std::unique_ptr<Event> event, QString description)
{
    if (!event)
        throw InvalidOperationError(QStringLiteral("Cannot record an empty event"));
    if (!m_entries.empty() && event->time() < m_entries.back().event->time())
        throw InvalidOperationError(QStringLiteral("Events must be recorded in chronological order"));
    m_entries.append(LogEntry{std::shared_ptr<const Event>(std::move(event)), std::move(description)});
}

int EventLogger::countOf(EventType t) const
{
    int n = 0;
    for (const LogEntry& e : m_entries)
        n += (e.event->type() == t) ? 1 : 0;
    return n;
}

QJsonArray EventLogger::toJson() const
{
    QJsonArray arr;
    for (const LogEntry& e : m_entries) {
        QJsonObject o = e.event->toJson(); // virtual: each event writes its own fields
        o[QStringLiteral("description")] = e.description;
        arr.append(o);
    }
    return arr;
}

} // namespace dr
