#include "models/Road.h"
#include "models/Exceptions.h"

namespace dr {

Road::Road(QString id, QString name, const Point2D& start, const Point2D& end, int lanes)
    : CityEntity(std::move(id), std::move(name), (start + end) * 0.5),
      m_start(start), m_end(end), m_lanes(lanes < 1 ? 1 : lanes)
{
}

QString Road::typeLabel() const
{
    return m_lanes >= 3 ? QStringLiteral("Avenue (%1 lanes)").arg(m_lanes)
                        : QStringLiteral("Street (%1 lanes)").arg(m_lanes);
}

QString Road::statusSummary() const
{
    return QStringLiteral("%1 - %2").arg(toString(m_condition),
                                         m_blocked ? QStringLiteral("BLOCKED") : QStringLiteral("open"));
}

bool Road::contains(const Point2D& p) const
{
    return distanceToSegment(p, m_start, m_end) <= width() / 2.0 + 3.0;
}

std::unique_ptr<CityEntity> Road::clone() const
{
    return std::make_unique<Road>(*this);
}

bool Road::acceptsIncident(EventType t) const
{
    // Accidents and infrastructure damage (e.g. a collapsed section) need an intact road.
    return (t == EventType::Accident || t == EventType::InfrastructureFailure)
        && m_condition == Condition::Normal;
}

void Road::resolveIncident(EventType t)
{
    if (t == EventType::Accident || t == EventType::InfrastructureFailure)
        clear();
}

void Road::recordDamage()
{
    if (m_condition != Condition::Normal)
        throw InvalidOperationError(QStringLiteral("%1 is not in a normal state").arg(name()));
    m_condition = Condition::Damaged;
    m_blocked = true;
}

void Road::recordAccident()
{
    if (m_condition == Condition::Accident)
        throw InvalidOperationError(QStringLiteral("%1 already has an active accident").arg(name()));
    m_condition = Condition::Accident;
    m_blocked = true;
}

void Road::clear()
{
    m_condition = Condition::Normal;
    m_blocked = false;
}

QJsonObject Road::toJson() const
{
    QJsonObject o = CityEntity::toJson();
    o[QStringLiteral("class")] = QStringLiteral("Road");
    o[QStringLiteral("x1")] = m_start.x();
    o[QStringLiteral("y1")] = m_start.y();
    o[QStringLiteral("x2")] = m_end.x();
    o[QStringLiteral("y2")] = m_end.y();
    o[QStringLiteral("lanes")] = m_lanes;
    o[QStringLiteral("condition")] = toString(m_condition);
    o[QStringLiteral("blocked")] = m_blocked;
    return o;
}

std::unique_ptr<Road> Road::fromJson(const QJsonObject& o)
{
    auto r = std::make_unique<Road>(
        o.value(QStringLiteral("id")).toString(), o.value(QStringLiteral("name")).toString(),
        Point2D(o.value(QStringLiteral("x1")).toDouble(), o.value(QStringLiteral("y1")).toDouble()),
        Point2D(o.value(QStringLiteral("x2")).toDouble(), o.value(QStringLiteral("y2")).toDouble()),
        o.value(QStringLiteral("lanes")).toInt(2));
    r->m_condition = conditionFromString(o.value(QStringLiteral("condition")).toString(QStringLiteral("Normal")));
    r->m_blocked = o.value(QStringLiteral("blocked")).toBool(false);
    return r;
}

} // namespace dr
