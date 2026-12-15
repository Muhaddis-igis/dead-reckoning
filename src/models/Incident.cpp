#include "models/Incident.h"

#include <QJsonArray>
#include <algorithm>

namespace dr {

Incident::Incident(QString id, EventType type, QString targetId, int severity, SimTime startedAt)
    : m_id(std::move(id)), m_type(type), m_targetId(std::move(targetId)),
      m_severity(std::clamp(severity, 1, 3)), m_startedAt(startedAt)
{
}

QString Incident::severityLabel() const
{
    static const char* labels[] = {"Minor", "Major", "Critical"};
    return QString::fromLatin1(labels[m_severity - 1]);
}

void Incident::addResponder(const QString& vehicleId)
{
    if (!m_responders.contains(vehicleId))
        m_responders.append(vehicleId);
    if (m_status == IncidentStatus::Active)
        m_status = IncidentStatus::Responding;
}

void Incident::resolve(const SimTime& when)
{
    m_status = IncidentStatus::Resolved;
    m_resolvedAt = when;
}

QJsonObject Incident::toJson() const
{
    QJsonObject o;
    o[QStringLiteral("id")] = m_id;
    o[QStringLiteral("type")] = toString(m_type);
    o[QStringLiteral("target")] = m_targetId;
    o[QStringLiteral("severity")] = m_severity;
    o[QStringLiteral("startedAt")] = m_startedAt.totalMinutes();
    o[QStringLiteral("status")] = toString(m_status);
    o[QStringLiteral("responders")] = QJsonArray::fromStringList(m_responders);
    o[QStringLiteral("resolvedAt")] = m_resolvedAt.totalMinutes();
    return o;
}

Incident Incident::fromJson(const QJsonObject& o)
{
    Incident inc(o.value(QStringLiteral("id")).toString(),
                 eventTypeFromString(o.value(QStringLiteral("type")).toString()),
                 o.value(QStringLiteral("target")).toString(), o.value(QStringLiteral("severity")).toInt(1),
                 SimTime(o.value(QStringLiteral("startedAt")).toInt()));
    inc.m_status = incidentStatusFromString(o.value(QStringLiteral("status")).toString(QStringLiteral("Active")));
    for (const auto& r : o.value(QStringLiteral("responders")).toArray())
        inc.m_responders.append(r.toString());
    inc.m_resolvedAt = SimTime(o.value(QStringLiteral("resolvedAt")).toInt());
    return inc;
}

} // namespace dr
