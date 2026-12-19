#include "controllers/EntityPresenter.h"

#include "models/Building.h"
#include "models/City.h"
#include "models/EmergencyVehicle.h"
#include "models/Road.h"
#include "models/RoadNetwork.h"
#include "models/Shapes.h"
#include "models/UtilityFacility.h"
#include "simulation/EventLogger.h"

#include <algorithm>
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
    // Rectangles are placed at their centre; outlines at their interior point
    // (the centre of an L-shaped footprint can be outside the building).
    const Point2D origin = b.hasOutline() ? b.position() : f.center();
    QVariantList outline;
    double inner = std::min(f.width(), f.height());
    if (b.hasOutline()) {
        for (const Point2D& p : b.outline())
            outline << (p.x() - origin.x()) << (p.y() - origin.y());
        // Square around the origin that fits inside the outline (for roof details and flames).
        inner = std::max(6.0, distanceToRing(origin, b.outline()) * 1.41);
    }
    return {
        {QStringLiteral("entityId"), b.id()},
        {QStringLiteral("name"), b.name()},
        {QStringLiteral("buildingType"), toString(b.buildingType())},
        {QStringLiteral("cx"), sceneX(origin.x())},
        {QStringLiteral("cz"), sceneZ(origin.y())},
        {QStringLiteral("width"), f.width()},
        {QStringLiteral("depth"), f.height()},
        {QStringLiteral("outline"), outline},
        {QStringLiteral("inner"), inner},
        {QStringLiteral("boxX"), f.center().x() - origin.x()},
        {QStringLiteral("boxZ"), f.center().y() - origin.y()},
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
    const Polyline& path = r.path();
    QVariantList flat;
    for (const Point2D& p : path)
        flat << sceneX(p.x()) << sceneZ(p.y());

    auto angleOf = [](const Point2D& a, const Point2D& b) {
        return std::atan2(b.y() - a.y(), b.x() - a.x()) * 57.29577951308232;
    };
    auto place = [&](const Point2D& p, double angle, double length) {
        return QVariantMap{{QStringLiteral("x"), sceneX(p.x())}, {QStringLiteral("z"), sceneZ(p.y())},
                           {QStringLiteral("angle"), angle}, {QStringLiteral("length"), length}};
    };
    // Incident effects sit at the road's position (half way along it, where
    // the marker is and responders stop), turned to the piece they are on.
    const Point2D mid = r.position();
    std::size_t piece = 1;
    double nearest = 1e18;
    for (std::size_t i = 1; i < path.size(); ++i) {
        const double d = distanceToSegment(mid, path[i - 1], path[i]);
        if (d < nearest - 1e-9) {
            nearest = d;
            piece = i;
        }
    }
    // Barriers a little way in from each end of a closed road.
    const double inset = std::min(26.0, r.length() / 3.0);
    const Point2D startP = pointAlong(path, inset);
    const Point2D endP = pointAlong(path, r.length() - inset);
    return {
        {QStringLiteral("entityId"), r.id()},
        {QStringLiteral("name"), r.name()},
        {QStringLiteral("path"), flat},
        {QStringLiteral("mid"), place(mid, angleOf(path[piece - 1], path[piece]), distance(path[piece - 1], path[piece]))},
        {QStringLiteral("startCap"), place(startP, angleOf(path[0], path[1]), 0.0)},
        {QStringLiteral("endCap"), place(endP, angleOf(path[path.size() - 2], path.back()), 0.0)},
        {QStringLiteral("length"), r.length()},
        {QStringLiteral("width"), r.width()},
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
    const auto* building = dynamic_cast<const Building*>(target);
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
        // Marker height: just above the roof for buildings, low over the
        // carriageway for roads, so the pin points at the affected spot.
        {QStringLiteral("markerY"), building ? buildingHeight(*building) + 18.0 : 18.0},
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
    const double mpu = city.frame().metresPerUnit(); // metres per world unit
    addRow(rows, QStringLiteral("ID"), e->id());

    // Choose the detail layout from the dynamic type of the entity.
    if (const auto* b = dynamic_cast<const Building*>(e)) {
        addRow(rows, QStringLiteral("Type"), b->typeLabel());
        if (b->hasOutline())
            addRow(rows, QStringLiteral("Footprint"), QStringLiteral("%1 m\u00B2").arg(qRound(area(b->outline()) * mpu * mpu)));
        if (city.isImported())
            addRow(rows, QStringLiteral("Location"), city.frame().describe(b->position()));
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
            addRow(rows, QStringLiteral("Service radius"), QStringLiteral("%1 m").arg(qRound(u->serviceRadius() * mpu)));
        }
        addIncidentRows(rows, b->id(), city);
    } else if (const auto* r = dynamic_cast<const Road*>(e)) {
        addRow(rows, QStringLiteral("Road type"), r->typeLabel());
        addRow(rows, QStringLiteral("Length"), QStringLiteral("%1 m").arg(qRound(r->length() * mpu)));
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
        addRow(rows, QStringLiteral("Home base"),
               base ? base->name() : (v->baseId().isEmpty() ? QStringLiteral("Staging point") : v->baseId()));
        const Point2D p = v->positionAt(minutes);
        addRow(rows, QStringLiteral("Position"), city.frame().describe(p));
        addRow(rows, QStringLiteral("Speed"), QStringLiteral("%1 m/min").arg(qRound(v->speed() * mpu)));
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
    if (!e->sourceInfo().isEmpty())
        addRow(rows, QStringLiteral("Source data"), QString(e->sourceInfo()).replace(QStringLiteral(" \u00B7 "), QStringLiteral("\n")));
    return {
        {QStringLiteral("entityId"), e->id()},
        {QStringLiteral("title"), e->name()},
        {QStringLiteral("subtitle"), e->typeLabel()},
        {QStringLiteral("kind"), toString(e->kind())},
        {QStringLiteral("rows"), rows},
    };
}

} // namespace dr::ui
