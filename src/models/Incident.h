#pragma once
// Record of one incident inside the city state: what happened, where, who is
// responding. Association with entities is by ID (the City owns the objects).

#include "models/SimTime.h"
#include "models/Types.h"

#include <QJsonObject>
#include <QStringList>

namespace dr {

class Incident {
public:
    Incident(QString id, EventType type, QString targetId, int severity, SimTime startedAt);

    const QString& id() const { return m_id; }
    EventType type() const { return m_type; }
    const QString& targetId() const { return m_targetId; }
    int severity() const { return m_severity; }
    QString severityLabel() const;
    SimTime startedAt() const { return m_startedAt; }
    IncidentStatus status() const { return m_status; }
    bool isOpen() const { return m_status != IncidentStatus::Resolved; }
    const QStringList& responders() const { return m_responders; }
    SimTime resolvedAt() const { return m_resolvedAt; }

    void addResponder(const QString& vehicleId);
    void resolve(const SimTime& when);

    QJsonObject toJson() const;
    static Incident fromJson(const QJsonObject& o); // returns an object by value

private:
    QString m_id;
    EventType m_type;
    QString m_targetId;
    int m_severity;
    SimTime m_startedAt;
    IncidentStatus m_status = IncidentStatus::Active;
    // [CS-212: Composition] aggregation by ID: an incident lists its responders, it does not own them
    QStringList m_responders;
    SimTime m_resolvedAt;
};

} // namespace dr
