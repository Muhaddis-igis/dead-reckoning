#include "core/ResponseEvents.h"

#include "core/City.h"
#include "core/EmergencyVehicle.h"
#include "core/Exceptions.h"

namespace dr {

namespace {

EmergencyVehicle& requireUnit(City& city, const QString& id)
{
    if (auto* v = city.findAs<EmergencyVehicle>(id))
        return *v;
    throw InvalidTargetError(QStringLiteral("'%1' is not an emergency vehicle").arg(id));
}

Incident& requireOpenIncident(City& city, const QString& id)
{
    Incident* inc = city.incident(id);
    if (!inc)
        throw InvalidTargetError(QStringLiteral("No incident with ID '%1'").arg(id));
    if (!inc->isOpen())
        throw InvalidOperationError(QStringLiteral("%1 is already resolved").arg(id));
    return *inc;
}

QString nameOf(const City& city, const QString& id)
{
    const CityEntity* e = city.find(id);
    return e ? e->name() : id;
}

} // namespace

// --- DispatchEvent -------------------------------------------------------------

DispatchEvent::DispatchEvent(int seq, SimTime t, QString vehicleId, QString incidentId)
    : Event(seq, t), m_vehicleId(std::move(vehicleId)), m_incidentId(std::move(incidentId))
{
}

void DispatchEvent::apply(City& city) const
{
    EmergencyVehicle& unit = requireUnit(city, m_vehicleId);
    Incident& incident = requireOpenIncident(city, m_incidentId);

    if (!unit.canRespondTo(incident.type())) // virtual roleFor() decides
        throw InvalidTargetError(QStringLiteral("A %1 cannot respond to a %2")
                                     .arg(unit.typeLabel(), toString(incident.type()).toLower()));

    // Park responders side by side next to the incident location.
    const int n = int(incident.responders().size());
    const Point2D offset(-26.0 + 26.0 * (n % 3), 30.0 + 26.0 * (n / 3));
    unit.dispatch(m_incidentId, city[incident.targetId()].position() + offset, time());
    incident.addResponder(m_vehicleId);
}

QString DispatchEvent::describe(const City& city) const
{
    const Incident* inc = city.incident(m_incidentId);
    const auto* unit = city.findAs<Vehicle>(m_vehicleId);
    QString text = QStringLiteral("%1 dispatched to %2").arg(nameOf(city, m_vehicleId), m_incidentId);
    if (inc)
        text += QStringLiteral(" (%1)").arg(nameOf(city, inc->targetId()));
    if (unit && unit->assignedIncident() == m_incidentId && unit->status() == VehicleStatus::Dispatched)
        text += QStringLiteral(", ETA %1").arg(unit->eta().toString());
    return text;
}

QJsonObject DispatchEvent::toJson() const
{
    QJsonObject o = Event::toJson();
    o[QStringLiteral("vehicle")] = m_vehicleId;
    o[QStringLiteral("incident")] = m_incidentId;
    return o;
}

// --- ArrivalEvent --------------------------------------------------------------

ArrivalEvent::ArrivalEvent(int seq, SimTime t, QString vehicleId, QString incidentId)
    : Event(seq, t), m_vehicleId(std::move(vehicleId)), m_incidentId(std::move(incidentId))
{
}

void ArrivalEvent::apply(City& city) const
{
    EmergencyVehicle& unit = requireUnit(city, m_vehicleId);
    if (unit.assignedIncident() != m_incidentId)
        throw InvalidOperationError(QStringLiteral("%1 is not assigned to %2").arg(unit.name(), m_incidentId));
    unit.arrive();
}

QString ArrivalEvent::describe(const City& city) const
{
    return QStringLiteral("%1 arrived on scene of %2").arg(nameOf(city, m_vehicleId), m_incidentId);
}

QJsonObject ArrivalEvent::toJson() const
{
    QJsonObject o = Event::toJson();
    o[QStringLiteral("vehicle")] = m_vehicleId;
    o[QStringLiteral("incident")] = m_incidentId;
    return o;
}

// --- ResolutionEvent -----------------------------------------------------------

ResolutionEvent::ResolutionEvent(int seq, SimTime t, QString incidentId, QString targetId)
    : Event(seq, t), m_incidentId(std::move(incidentId)), m_targetId(std::move(targetId))
{
}

void ResolutionEvent::apply(City& city) const
{
    Incident& incident = requireOpenIncident(city, m_incidentId);

    // Rule: a primary responder for this incident type must be on scene.
    bool primaryOnScene = false;
    for (const QString& vid : incident.responders()) {
        const auto* unit = city.findAs<EmergencyVehicle>(vid);
        if (unit && unit->status() == VehicleStatus::OnScene
            && unit->roleFor(incident.type()) == ResponseRole::Primary)
            primaryOnScene = true;
    }
    if (!primaryOnScene)
        throw InvalidOperationError(
            QStringLiteral("%1 cannot be resolved until a primary responder is on scene").arg(m_incidentId));

    city[incident.targetId()].resolveIncident(incident.type()); // polymorphic recovery
    for (const QString& vid : incident.responders()) {
        auto* unit = city.findAs<EmergencyVehicle>(vid);
        if (unit && unit->assignedIncident() == m_incidentId)
            unit->release();
    }
    incident.resolve(time());
}

QString ResolutionEvent::describe(const City& city) const
{
    const CityEntity* target = city.find(m_targetId);
    QString text = QStringLiteral("%1 resolved at %2").arg(m_incidentId, nameOf(city, m_targetId));
    if (target)
        text += QStringLiteral(" - now %1").arg(toString(target->condition()).toLower());
    return text;
}

QJsonObject ResolutionEvent::toJson() const
{
    QJsonObject o = Event::toJson();
    o[QStringLiteral("incident")] = m_incidentId;
    o[QStringLiteral("target")] = m_targetId;
    return o;
}

} // namespace dr
