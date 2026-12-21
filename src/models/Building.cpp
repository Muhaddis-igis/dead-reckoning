#include "models/Building.h"
#include "models/Exceptions.h"

#include <QJsonArray>
#include <algorithm>

namespace dr {

namespace {
Ring checkedOutline(Ring outline, const QString& id)
{
    if (outline.size() < 3 || area(outline) <= 0.0)
        throw InvalidTargetError(QStringLiteral("Building %1 needs a polygon with an area").arg(id));
    return outline;
}
} // namespace

Building::Building(QString id, QString name, BuildingType type, const Rect2D& footprint, int floors)
    : CityEntity(std::move(id), std::move(name), footprint.center()),
      m_type(type), m_footprint(footprint), m_floors(std::max(1, floors))
{
}

Building::Building(QString id, QString name, BuildingType type, Ring outline, int floors)
    : CityEntity(id, std::move(name), Point2D()),
      m_type(type), m_outline(checkedOutline(std::move(outline), id)),
      m_footprint(boundsOf(m_outline)), m_floors(std::max(1, floors))
{
    setPosition(interiorPoint(m_outline)); // centroid can lie outside an L-shaped building
}

QString Building::statusSummary() const
{
    return QStringLiteral("%1 - %2 (%3% integrity)")
        .arg(typeLabel(), toString(m_condition))
        .arg(m_integrity);
}

bool Building::contains(const Point2D& p) const
{
    // [CS-212: Procedural programming] the object method delegates to a procedural algorithm
    return m_outline.empty() ? m_footprint.contains(p) : pointInPolygon(p, m_outline);
}

std::unique_ptr<CityEntity> Building::clone() const
{
    return std::make_unique<Building>(*this);
}

bool Building::acceptsIncident(EventType t) const
{
    // A building can catch fire unless it is already burning.
    return t == EventType::Fire && m_condition != Condition::OnFire;
}

void Building::resolveIncident(EventType t)
{
    if (t == EventType::Fire)
        extinguish();
}

void Building::ignite(int severity)
{
    if (m_condition == Condition::OnFire)
        throw InvalidOperationError(QStringLiteral("%1 is already on fire").arg(name()));
    m_condition = Condition::OnFire;
    applyDamage(15 * std::clamp(severity, 1, 3));
}

void Building::extinguish()
{
    if (m_condition == Condition::OnFire)
        m_condition = Condition::FireDamaged;
}

void Building::applyDamage(int percent)
{
    m_integrity = std::clamp(m_integrity - std::max(0, percent), 0, 100);
}

void Building::restoreState(Condition c, int integrity)
{
    m_condition = c;
    m_integrity = std::clamp(integrity, 0, 100);
}

void Building::writeBuildingFields(QJsonObject& o) const
{
    o[QStringLiteral("buildingType")] = toString(m_type);
    o[QStringLiteral("left")] = m_footprint.x();
    o[QStringLiteral("top")] = m_footprint.y();
    o[QStringLiteral("width")] = m_footprint.width();
    o[QStringLiteral("height")] = m_footprint.height();
    if (!m_outline.empty()) {
        QJsonArray outline;
        for (const Point2D& p : m_outline)
            outline.append(QJsonArray{p.x(), p.y()});
        o[QStringLiteral("outline")] = outline;
    }
    o[QStringLiteral("floors")] = m_floors;
    o[QStringLiteral("condition")] = toString(m_condition);
    o[QStringLiteral("integrity")] = m_integrity;
}

Ring Building::readOutline(const QJsonObject& o)
{
    Ring ring;
    for (const auto& v : o.value(QStringLiteral("outline")).toArray()) {
        const QJsonArray pt = v.toArray();
        if (pt.size() != 2)
            throw PersistenceError(QStringLiteral("Building %1 has an invalid outline point")
                                       .arg(o.value(QStringLiteral("id")).toString()));
        ring.emplace_back(pt.at(0).toDouble(), pt.at(1).toDouble());
    }
    if (!ring.empty() && (ring.size() < 3 || area(ring) <= 0.0))
        throw PersistenceError(QStringLiteral("Building %1 has a degenerate outline")
                                   .arg(o.value(QStringLiteral("id")).toString()));
    return ring;
}

QJsonObject Building::toJson() const
{
    QJsonObject o = CityEntity::toJson(); // reuse the base-class part
    o[QStringLiteral("class")] = QStringLiteral("Building");
    writeBuildingFields(o);
    return o;
}

std::unique_ptr<Building> Building::fromJson(const QJsonObject& o)
{
    const QString id = o.value(QStringLiteral("id")).toString();
    const QString name = o.value(QStringLiteral("name")).toString();
    const BuildingType type = buildingTypeFromString(o.value(QStringLiteral("buildingType")).toString());
    const int floors = o.value(QStringLiteral("floors")).toInt(2);
    Ring outline = readOutline(o);
    std::unique_ptr<Building> b =
        outline.empty()
            ? std::make_unique<Building>(id, name, type,
                                         Rect2D(o.value(QStringLiteral("left")).toDouble(),
                                                o.value(QStringLiteral("top")).toDouble(),
                                                o.value(QStringLiteral("width")).toDouble(),
                                                o.value(QStringLiteral("height")).toDouble()),
                                         floors)
            : std::make_unique<Building>(id, name, type, std::move(outline), floors);
    b->restoreState(conditionFromString(o.value(QStringLiteral("condition")).toString(QStringLiteral("Normal"))),
                    o.value(QStringLiteral("integrity")).toInt(100));
    return b;
}

} // namespace dr
