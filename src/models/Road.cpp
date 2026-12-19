#include "models/Road.h"
#include "models/Exceptions.h"

#include <QJsonArray>

namespace dr {

namespace {
Polyline checkedPath(Polyline path, const QString& id)
{
    if (path.size() < 2)
        throw InvalidTargetError(QStringLiteral("Road %1 needs at least two points").arg(id));
    return path;
}
} // namespace

Road::Road(QString id, QString name, const Point2D& start, const Point2D& end, int lanes)
    : Road(std::move(id), std::move(name), Polyline{start, end}, lanes)
{
}

Road::Road(QString id, QString name, Polyline path, int lanes, QString category)
    : CityEntity(id, std::move(name), Point2D()),
      m_path(checkedPath(std::move(path), id)),
      m_length(pathLength(m_path)),
      m_lanes(lanes < 1 ? 1 : lanes),
      m_category(std::move(category))
{
    setPosition(pointAlong(m_path, m_length / 2.0)); // middle of the road, along its course
}

QString Road::typeLabel() const
{
    if (!m_category.isEmpty()) {
        QString c = m_category;
        c.replace(QLatin1Char('_'), QLatin1Char(' '));
        c[0] = c[0].toUpper();
        return QStringLiteral("%1 road (%2 %3)").arg(c).arg(m_lanes)
            .arg(m_lanes == 1 ? QStringLiteral("lane") : QStringLiteral("lanes"));
    }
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
    return distanceToPath(p, m_path) <= width() / 2.0 + 3.0;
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
    o[QStringLiteral("x1")] = start().x();
    o[QStringLiteral("y1")] = start().y();
    o[QStringLiteral("x2")] = end().x();
    o[QStringLiteral("y2")] = end().y();
    if (m_path.size() > 2) {
        QJsonArray path;
        for (const Point2D& p : m_path)
            path.append(QJsonArray{p.x(), p.y()});
        o[QStringLiteral("path")] = path;
    }
    if (!m_category.isEmpty())
        o[QStringLiteral("category")] = m_category;
    o[QStringLiteral("lanes")] = m_lanes;
    o[QStringLiteral("condition")] = toString(m_condition);
    o[QStringLiteral("blocked")] = m_blocked;
    return o;
}

std::unique_ptr<Road> Road::fromJson(const QJsonObject& o)
{
    Polyline path;
    for (const auto& v : o.value(QStringLiteral("path")).toArray()) {
        const QJsonArray pt = v.toArray();
        if (pt.size() != 2)
            throw PersistenceError(QStringLiteral("Road %1 has an invalid path point")
                                       .arg(o.value(QStringLiteral("id")).toString()));
        path.emplace_back(pt.at(0).toDouble(), pt.at(1).toDouble());
    }
    if (path.empty()) // straight road (format 1 files and the built-in city)
        path = {Point2D(o.value(QStringLiteral("x1")).toDouble(), o.value(QStringLiteral("y1")).toDouble()),
                Point2D(o.value(QStringLiteral("x2")).toDouble(), o.value(QStringLiteral("y2")).toDouble())};
    if (path.size() < 2)
        throw PersistenceError(QStringLiteral("Road %1 has fewer than two points")
                                   .arg(o.value(QStringLiteral("id")).toString()));
    auto r = std::make_unique<Road>(o.value(QStringLiteral("id")).toString(), o.value(QStringLiteral("name")).toString(),
                                    std::move(path), o.value(QStringLiteral("lanes")).toInt(2),
                                    o.value(QStringLiteral("category")).toString());
    r->m_condition = conditionFromString(o.value(QStringLiteral("condition")).toString(QStringLiteral("Normal")));
    r->m_blocked = o.value(QStringLiteral("blocked")).toBool(false);
    return r;
}

} // namespace dr
