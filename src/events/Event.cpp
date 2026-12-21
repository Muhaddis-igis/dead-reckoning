#include "events/Event.h"

#include "models/City.h"
#include "models/Exceptions.h"
#include "events/IncidentEvents.h"
#include "events/ResponseEvents.h"

namespace dr {

Event::Event(int sequence, SimTime time) : m_sequence(sequence), m_time(time) {}

QJsonObject Event::toJson() const
{
    QJsonObject o;
    o[QStringLiteral("seq")] = m_sequence;
    o[QStringLiteral("type")] = toString(type());
    o[QStringLiteral("time")] = m_time.totalMinutes();
    return o;
}

std::unique_ptr<Event> Event::fromJson(const QJsonObject& o)
{
    const int seq = o.value(QStringLiteral("seq")).toInt();
    const SimTime t(o.value(QStringLiteral("time")).toInt());
    const QString target = o.value(QStringLiteral("target")).toString();
    const QString incident = o.value(QStringLiteral("incident")).toString();
    const QString vehicle = o.value(QStringLiteral("vehicle")).toString();
    const int severity = o.value(QStringLiteral("severity")).toInt(1);

    // [CS-212: Flow control and composite data types] switch over an enum chooses the class to create
    switch (eventTypeFromString(o.value(QStringLiteral("type")).toString())) {
    case EventType::Fire:
        return std::make_unique<FireEvent>(seq, t, target, incident, severity);
    case EventType::Accident:
        return std::make_unique<AccidentEvent>(seq, t, target, incident, severity);
    case EventType::InfrastructureFailure:
        return std::make_unique<InfrastructureFailureEvent>(seq, t, target, incident, severity);
    case EventType::Dispatch:
        return std::make_unique<DispatchEvent>(seq, t, vehicle, incident);
    case EventType::Arrival:
        return std::make_unique<ArrivalEvent>(seq, t, vehicle, incident);
    case EventType::Resolution:
        return std::make_unique<ResolutionEvent>(seq, t, incident, target);
    case EventType::Return:
        return std::make_unique<ReturnEvent>(seq, t, vehicle);
    }
    throw PersistenceError(QStringLiteral("Unsupported event in file"));
}

// --- IncidentEvent -------------------------------------------------------------

IncidentEvent::IncidentEvent(int sequence, SimTime time, QString targetId, QString incidentId,
                             int severity)
    : Event(sequence, time), m_targetId(std::move(targetId)), m_incidentId(std::move(incidentId)),
      m_severity(severity < 1 ? 1 : (severity > 3 ? 3 : severity))
{
}

void IncidentEvent::apply(City& city) const
{
    CityEntity& target = city[m_targetId]; // throws InvalidTargetError if unknown

    // Polymorphic check: each entity class decides which incidents it accepts.
    // [CS-212: Polymorphism and abstract classes] virtual call through a base-class reference
    // [CS-212: Exception handling] a rule violation throws
    if (!target.acceptsIncident(type()))
        throw InvalidTargetError(QStringLiteral("%1 (%2) cannot have a %3 incident in its current state")
                                     .arg(target.name(), target.typeLabel(), toString(type()).toLower()));
    if (const Incident* open = city.openIncidentOn(m_targetId))
        throw InvalidOperationError(QStringLiteral("%1 already has an open incident (%2)")
                                        .arg(target.name(), open->id()));

    applyEffect(target); // the type-specific part (virtual hook)
    city.addIncident(Incident(m_incidentId, type(), m_targetId, m_severity, time()));
}

QString IncidentEvent::describe(const City& city) const
{
    const CityEntity* target = city.find(m_targetId);
    // [CS-212: Arrays, strings and functions] array of C strings indexed by severity, QString::arg formatting
    static const char* sev[] = {"minor", "major", "critical"};
    return QStringLiteral("%1: %2 %3 at %4")
        .arg(m_incidentId, QLatin1String(sev[m_severity - 1]), effectText(),
             target ? target->name() : m_targetId);
}

QJsonObject IncidentEvent::toJson() const
{
    QJsonObject o = Event::toJson();
    o[QStringLiteral("target")] = m_targetId;
    o[QStringLiteral("incident")] = m_incidentId;
    o[QStringLiteral("severity")] = m_severity;
    return o;
}

} // namespace dr
