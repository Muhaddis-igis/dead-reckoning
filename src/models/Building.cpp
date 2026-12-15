#include "models/Building.h"
#include "models/Exceptions.h"

#include <algorithm>

namespace dr {

Building::Building(QString id, QString name, BuildingType type, const Rect2D& footprint, int floors)
    : CityEntity(std::move(id), std::move(name), footprint.center()),
      m_type(type), m_footprint(footprint), m_floors(std::max(1, floors))
{
}

QString Building::statusSummary() const
{
    return QStringLiteral("%1 - %2 (%3% integrity)")
        .arg(typeLabel(), toString(m_condition))
        .arg(m_integrity);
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
    o[QStringLiteral("floors")] = m_floors;
    o[QStringLiteral("condition")] = toString(m_condition);
    o[QStringLiteral("integrity")] = m_integrity;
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
    auto b = std::make_unique<Building>(
        o.value(QStringLiteral("id")).toString(), o.value(QStringLiteral("name")).toString(),
        buildingTypeFromString(o.value(QStringLiteral("buildingType")).toString()),
        Rect2D(o.value(QStringLiteral("left")).toDouble(), o.value(QStringLiteral("top")).toDouble(),
               o.value(QStringLiteral("width")).toDouble(), o.value(QStringLiteral("height")).toDouble()),
        o.value(QStringLiteral("floors")).toInt(2));
    b->restoreState(conditionFromString(o.value(QStringLiteral("condition")).toString(QStringLiteral("Normal"))),
                    o.value(QStringLiteral("integrity")).toInt(100));
    return b;
}

} // namespace dr
