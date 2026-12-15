#include "events/ResponseEvents.h"

#include "models/City.h"
#include "models/EmergencyVehicle.h"
#include "models/Exceptions.h"
#include "models/RoadNetwork.h"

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

    // Responders park one behind the other on the road next to the incident:
    // offsetting the goal along both axes shifts its projection along the road.
    static const double offsets[] = {0.0, 30.0, -30.0, 60.0, -60.0, 90.0};
    const double k = offsets[incident.responders().size() % 6];
    const Point2D goal = city[incident.targetId()].position() + Point2D(k, k);
    unit.dispatch(m_incidentId, RoadNetwork(city).route(unit.position(), goal), time());
    incident.addResponder(m_vehicleId);
}

QString DispatchEvent::describe(const City& city) const
{
    const Incident* inc = city.incident(m_incidentId);
    const auto* unit = city.findAs<Vehicle>(m_vehicleId);
    QString text = QStringLiteral("%1 dispatched to %2").arg(nameOf(city, m_vehicleId), m_incidentId);
    if (inc)
        text += QStringLiteral(" (%1)").arg(nameOf(city, inc->targetId()));
    if (unit && unit->assignedIncident() == m_incidentId && unit->status() == VehicleStatus::Responding)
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
        if (unit && unit->status() == VehicleStatus::AtScene
            && unit->roleFor(incident.type()) == ResponseRole::Primary)
            primaryOnScene = true;
    }
    if (!primaryOnScene)
        throw InvalidOperationError(
            QStringLiteral("%1 cannot be resolved until a primary responder is on scene").arg(m_incidentId));

    city[incident.targetId()].resolveIncident(incident.type()); // polymorphic recovery
    incident.resolve(time());

    // Send every unit of this incident back to base along the (now updated) roads.
    const RoadNetwork network(city);
    for (const QString& vid : incident.responders()) {
        auto* unit = city.findAs<EmergencyVehicle>(vid);
        if (!unit || unit->assignedIncident() != m_incidentId)
            continue;
        if (unit->status() == VehicleStatus::AtScene || unit->status() == VehicleStatus::Responding) {
            const Point2D here = unit->positionAt(time().totalMinutes());
            Route back = network.route(here, unit->home());
            back.push_back(unit->home());
            unit->returnToBase(std::move(back), time());
        }
    }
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

namespace dr {

// --- ReturnEvent ---------------------------------------------------------------

ReturnEvent::ReturnEvent(int seq, SimTime t, QString vehicleId)
    : Event(seq, t), m_vehicleId(std::move(vehicleId))
{
}

void ReturnEvent::apply(City& city) const
{
    requireUnit(city, m_vehicleId).finishReturn();
}

QString ReturnEvent::describe(const City& city) const
{
    const auto* unit = city.findAs<EmergencyVehicle>(m_vehicleId);
    const CityEntity* base = unit ? city.find(unit->baseId()) : nullptr;
    return QStringLiteral("%1 back at %2 and available")
        .arg(nameOf(city, m_vehicleId), base ? base->name() : QStringLiteral("base"));
}

QJsonObject ReturnEvent::toJson() const
{
    QJsonObject o = Event::toJson();
    o[QStringLiteral("vehicle")] = m_vehicleId;
    return o;
}

} // namespace dr
