#include "controllers/EntityPresenter.h"

#include "models/Building.h"
#include "models/City.h"
#include "models/EmergencyVehicle.h"
#include "models/Road.h"
#include "models/RoadNetwork.h"
#include "models/UtilityFacility.h"
#include "simulation/EventLogger.h"

#include <cmath>

namespace dr::ui {

namespace {
QString conditionTone(Condition c)
{
    switch (c) {
    case Condition::Normal:      return QStringLiteral("ok");
    case Condition::OnFire:      return QStringLiteral("danger");
    case Condition::FireDamaged: return QStringLiteral("warning");
    case Condition::Accident:    return QStringLiteral("fire");
    case Condition::Damaged:     return QStringLiteral("warning");
    case Condition::Failed:      return QStringLiteral("failure");
    }
    return {};
}

QString incidentKey(EventType t)
{
    switch (t) {
    case EventType::Fire:                  return QStringLiteral("fire");
    case EventType::Accident:              return QStringLiteral("accident");
    case EventType::InfrastructureFailure: return QStringLiteral("failure");
    default:                               return QString();
    }
}

QString vehicleClass(const EmergencyVehicle& v) { return v.className(); }
} // namespace

double EntityPresenter::sceneX(double worldX) { return worldX - City::WorldWidth / 2.0; }
double EntityPresenter::sceneZ(double worldY) { return worldY - City::WorldHeight / 2.0; }

double EntityPresenter::buildingHeight(const Building& b)
{
    if (b.buildingType() == BuildingType::Utility)
        return 26.0;
    return 8.0 + 11.0 * b.floors();
}

void EntityPresenter::addRow(QVariantList& rows, const QString& label, const QString& value, const QString& tone)
{
    rows.append(QVariantMap{{QStringLiteral("label"), label},
                            {QStringLiteral("value"), value},
                            {QStringLiteral("tone"), tone}});
}

QVariantMap EntityPresenter::buildingRow(const Building& b, const City& city)
{
    const auto* u = dynamic_cast<const UtilityFacility*>(&b);
    const Incident* inc = city.openIncidentOn(b.id());
    const Rect2D& f = b.footprint();
    return {
        {QStringLiteral("entityId"), b.id()},
        {QStringLiteral("name"), b.name()},
        {QStringLiteral("buildingType"), toString(b.buildingType())},
        {QStringLiteral("cx"), sceneX(f.center().x())},
        {QStringLiteral("cz"), sceneZ(f.center().y())},
        {QStringLiteral("width"), f.width()},
        {QStringLiteral("depth"), f.height()},
        {QStringLiteral("height"), buildingHeight(b)},
        {QStringLiteral("floors"), b.floors()},
        {QStringLiteral("condition"), toString(b.condition())},
        {QStringLiteral("integrity"), b.integrity()},
        {QStringLiteral("isUtility"), u != nullptr},
        {QStringLiteral("service"), u ? toString(u->service()) : QString()},
        {QStringLiteral("serviceOnline"), u ? u->isOnline() : true},
        {QStringLiteral("serviceRadius"), u ? u->serviceRadius() : 0},
        {QStringLiteral("incidentType"), inc ? incidentKey(inc->type()) : QString()},
        {QStringLiteral("severity"), inc ? inc->severity() : 0},
        {QStringLiteral("variant"), int(qHash(b.id()) % 4)},
    };
}

QVariantMap EntityPresenter::roadRow(const Road& r, const City& city)
{
    const Incident* inc = city.openIncidentOn(r.id());
    const Point2D mid = (r.start() + r.end()) * 0.5;
    const double angle = std::atan2(r.end().y() - r.start().y(), r.end().x() - r.start().x()) * 57.29577951308232;
    return {
        {QStringLiteral("entityId"), r.id()},
        {QStringLiteral("name"), r.name()},
        {QStringLiteral("cx"), sceneX(mid.x())},
        {QStringLiteral("cz"), sceneZ(mid.y())},
        {QStringLiteral("length"), r.length()},
        {QStringLiteral("width"), r.width()},
        {QStringLiteral("angle"), angle},
        {QStringLiteral("lanes"), r.lanes()},
        {QStringLiteral("condition"), toString(r.condition())},
        {QStringLiteral("blocked"), r.isBlocked()},
        {QStringLiteral("incidentType"), inc ? incidentKey(inc->type()) : QString()},
    };
}

QVariantMap EntityPresenter::vehicleRow(const EmergencyVehicle& v, double minutes)
{
    const Point2D p = v.positionAt(minutes);
    QVariantList route;
    if (v.isMoving())
        for (const Point2D& pt : v.route())
            route.append(QVariantMap{{QStringLiteral("x"), sceneX(pt.x())}, {QStringLiteral("z"), sceneZ(pt.y())}});
    return {
        {QStringLiteral("entityId"), v.id()},
        {QStringLiteral("name"), v.name()},
        {QStringLiteral("vehicleClass"), vehicleClass(v)},
        {QStringLiteral("typeLabel"), v.typeLabel()},
        {QStringLiteral("x"), sceneX(p.x())},
        {QStringLiteral("z"), sceneZ(p.y())},
        {QStringLiteral("heading"), v.headingAt(minutes)},
        {QStringLiteral("status"), toString(v.status())},
        {QStringLiteral("moving"), v.isMoving()},
        {QStringLiteral("incident"), v.assignedIncident()},
        {QStringLiteral("eta"), v.isMoving() ? v.eta().toString() : QString()},
        {QStringLiteral("route"), route},
    };
}

QVariantMap EntityPresenter::incidentRow(const Incident& i, const City& city)
{
    const CityEntity* target = city.find(i.targetId());
    const Point2D p = target ? target->position() : Point2D();
    return {
        {QStringLiteral("entityId"), i.id()},
        {QStringLiteral("type"), incidentKey(i.type())},
        {QStringLiteral("typeLabel"), toString(i.type())},
        {QStringLiteral("targetId"), i.targetId()},
        {QStringLiteral("targetName"), target ? target->name() : i.targetId()},
        {QStringLiteral("targetKind"), target ? toString(target->kind()) : QString()},
        {QStringLiteral("severity"), i.severity()},
        {QStringLiteral("severityLabel"), i.severityLabel()},
        {QStringLiteral("status"), toString(i.status())},
        {QStringLiteral("responders"), i.responders().size()},
        {QStringLiteral("started"), i.startedAt().toString()},
        {QStringLiteral("x"), sceneX(p.x())},
        {QStringLiteral("z"), sceneZ(p.y())},
    };
}

QVariantMap EntityPresenter::eventRow(const LogEntry& e, int index, const City& city)
{
    const CityEntity* target = city.find(e.event->targetId());
    return {
        {QStringLiteral("seq"), e.event->sequence()},
        {QStringLiteral("eventIndex"), index},
        {QStringLiteral("time"), e.event->time().toString()},
        {QStringLiteral("type"), incidentKey(e.event->type()).isEmpty() ? toString(e.event->type()).toLower()
                                                                        : incidentKey(e.event->type())},
        {QStringLiteral("typeLabel"), toString(e.event->type())},
        {QStringLiteral("targetId"), e.event->targetId()},
        {QStringLiteral("targetName"), target ? target->name() : e.event->targetId()},
        {QStringLiteral("description"), e.description},
    };
}

void EntityPresenter::addIncidentRows(QVariantList& rows, const QString& entityId, const City& city)
{
    if (const Incident* inc = city.openIncidentOn(entityId)) {
        addRow(rows, QStringLiteral("Incident"),
               QStringLiteral("%1 - %2 (%3)").arg(inc->id(), toString(inc->type()), inc->severityLabel()),
               incidentKey(inc->type()));
        addRow(rows, QStringLiteral("Incident status"), toString(inc->status()));
        addRow(rows, QStringLiteral("Started"), inc->startedAt().toString());
        addRow(rows, QStringLiteral("Responders"),
               inc->responders().isEmpty() ? QStringLiteral("None yet") : inc->responders().join(QStringLiteral(", ")));
        return;
    }
    int past = 0;
    for (const Incident& i : city.incidents())
        past += i.targetId() == entityId ? 1 : 0;
    addRow(rows, QStringLiteral("Incident"),
           past ? QStringLiteral("None open (%1 resolved)").arg(past) : QStringLiteral("None"));
}

QVariantMap EntityPresenter::details(const QString& id, const City& city, double minutes)
{
    const CityEntity* e = city.find(id);
    if (!e)
        return {};
    QVariantList rows;
    addRow(rows, QStringLiteral("ID"), e->id());

    // Choose the detail layout from the dynamic type of the entity.
    if (const auto* b = dynamic_cast<const Building*>(e)) {
        addRow(rows, QStringLiteral("Type"), b->typeLabel());
        addRow(rows, QStringLiteral("Height"),
               QStringLiteral("%1 m (%2 %3)")
                   .arg(qRound(buildingHeight(*b) / 3.0))
                   .arg(b->floors())
                   .arg(b->floors() == 1 ? QStringLiteral("floor") : QStringLiteral("floors")));
        addRow(rows, QStringLiteral("Condition"), toString(b->condition()), conditionTone(b->condition()));
        addRow(rows, QStringLiteral("Structural integrity"), QStringLiteral("%1 %").arg(b->integrity()),
               b->integrity() >= 80 ? QStringLiteral("ok") : b->integrity() >= 50 ? QStringLiteral("warning")
                                                                                    : QStringLiteral("danger"));
        if (const auto* u = dynamic_cast<const UtilityFacility*>(b)) {
            addRow(rows, QStringLiteral("Service"), toString(u->service()));
            addRow(rows, QStringLiteral("Service status"), u->isOnline() ? QStringLiteral("Online") : QStringLiteral("OFFLINE"),
                   u->isOnline() ? QStringLiteral("ok") : QStringLiteral("failure"));
            addRow(rows, QStringLiteral("Service radius"), QStringLiteral("%1 m").arg(u->serviceRadius()));
        }
        addIncidentRows(rows, b->id(), city);
    } else if (const auto* r = dynamic_cast<const Road*>(e)) {
        addRow(rows, QStringLiteral("Road type"), r->typeLabel());
        addRow(rows, QStringLiteral("Length"), QStringLiteral("%1 m").arg(qRound(r->length())));
        addRow(rows, QStringLiteral("Condition"), toString(r->condition()), conditionTone(r->condition()));
        addRow(rows, QStringLiteral("Traffic"), r->isBlocked() ? QStringLiteral("CLOSED") : QStringLiteral("Open"),
               r->isBlocked() ? QStringLiteral("danger") : QStringLiteral("ok"));
        addRow(rows, QStringLiteral("Connects to"), RoadNetwork(city).connectedRoads(r->id()).join(QStringLiteral(", ")));
        addIncidentRows(rows, r->id(), city);
    } else if (const auto* v = dynamic_cast<const EmergencyVehicle*>(e)) {
        addRow(rows, QStringLiteral("Vehicle type"), v->typeLabel());
        const QString tone = v->isAvailable() ? QStringLiteral("ok")
                           : v->status() == VehicleStatus::AtScene ? QStringLiteral("fire") : QStringLiteral("info");
        addRow(rows, QStringLiteral("Status"), toString(v->status()), tone);
        const CityEntity* base = city.find(v->baseId());
        addRow(rows, QStringLiteral("Home base"), base ? base->name() : v->baseId());
        const Point2D p = v->positionAt(minutes);
        addRow(rows, QStringLiteral("Position"), QStringLiteral("x %1, y %2").arg(qRound(p.x())).arg(qRound(p.y())));
        addRow(rows, QStringLiteral("Speed"), QStringLiteral("%1 m/min").arg(qRound(v->speed())));
        const Incident* inc = city.incident(v->assignedIncident());
        const CityEntity* target = inc ? city.find(inc->targetId()) : nullptr;
        const bool returning = v->status() == VehicleStatus::Returning;
        addRow(rows, returning ? QStringLiteral("Last incident") : QStringLiteral("Assigned incident"),
               inc ? QStringLiteral("%1 - %2").arg(inc->id(), target ? target->name() : inc->targetId())
                   : QStringLiteral("None"));
        if (v->isMoving())
            addRow(rows, returning ? QStringLiteral("Back at base") : QStringLiteral("ETA"),
                   v->eta().toString(), QStringLiteral("info"));
        QStringList roles;
        for (EventType t : {EventType::Fire, EventType::Accident, EventType::InfrastructureFailure})
            if (v->canRespondTo(t))
                roles << QStringLiteral("%1 (%2)").arg(toString(t), toString(v->roleFor(t)).toLower());
        addRow(rows, QStringLiteral("Responds to"), roles.join(QStringLiteral("\n")));
    }
    return {
        {QStringLiteral("entityId"), e->id()},
        {QStringLiteral("title"), e->name()},
        {QStringLiteral("subtitle"), e->typeLabel()},
        {QStringLiteral("kind"), toString(e->kind())},
        {QStringLiteral("rows"), rows},
    };
}

} // namespace dr::ui
