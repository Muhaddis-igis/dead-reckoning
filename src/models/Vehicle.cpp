#include "models/Vehicle.h"
#include "models/Exceptions.h"

#include <QJsonArray>
#include <algorithm>
#include <cmath>

namespace dr {

namespace {
constexpr double kRadToDeg = 57.29577951308232;

double segmentHeading(const Point2D& a, const Point2D& b)
{
    return std::atan2(b.y() - a.y(), b.x() - a.x()) * kRadToDeg;
}
} // namespace

Vehicle::Vehicle(QString id, QString name, const Point2D& home)
    : CityEntity(std::move(id), std::move(name), home), m_home(home)
{
}

bool Vehicle::isMoving() const
{
    return m_status == VehicleStatus::Responding || m_status == VehicleStatus::Returning;
}

QString Vehicle::statusSummary() const
{
    if (m_status == VehicleStatus::Available)
        return QStringLiteral("%1 - Available at base").arg(typeLabel());
    return QStringLiteral("%1 - %2 (%3)").arg(typeLabel(), toString(m_status), m_incidentId);
}

double Vehicle::routeLength() const
{
    double len = 0.0;
    for (std::size_t i = 1; i < m_route.size(); ++i)
        len += distance(m_route[i - 1], m_route[i]);
    return len;
}

Point2D Vehicle::positionAt(double minutes) const
{
    if (!isMoving() || m_route.size() < 2)
        return position();
    const double total = double(m_eta - m_departedAt);
    const double t = total <= 0 ? 1.0 : std::clamp((minutes - m_departedAt.totalMinutes()) / total, 0.0, 1.0);
    double remaining = t * routeLength();
    for (std::size_t i = 1; i < m_route.size(); ++i) {
        const double seg = distance(m_route[i - 1], m_route[i]);
        if (remaining <= seg && seg > 0.0)
            return m_route[i - 1] + (m_route[i] - m_route[i - 1]) * (remaining / seg);
        remaining -= seg;
    }
    return m_route.back();
}

double Vehicle::headingAt(double minutes) const
{
    if (m_route.size() < 2)
        return 90.0; // parked facing "south" on the map
    if (!isMoving())
        return segmentHeading(m_route[m_route.size() - 2], m_route.back());
    const Point2D p = positionAt(minutes);
    // Heading of the segment the vehicle is currently on.
    double best = 1e18;
    double heading = 0.0;
    for (std::size_t i = 1; i < m_route.size(); ++i) {
        if (distance(m_route[i - 1], m_route[i]) < 1e-6)
            continue;
        const double d = distanceToSegment(p, m_route[i - 1], m_route[i]);
        if (d < best - 1e-6) {
            best = d;
            heading = segmentHeading(m_route[i - 1], m_route[i]);
        }
    }
    return heading;
}

void Vehicle::startTrip(Route route, const SimTime& now)
{
    if (route.empty())
        route = {position()};
    m_route = std::move(route);
    m_departedAt = now;
    const int minutes = std::max(1, int(std::ceil(routeLength() / speed())));
    m_eta = now + minutes;
}

void Vehicle::dispatch(const QString& incidentId, Route route, const SimTime& now)
{
    if (!isAvailable())
        throw InvalidOperationError(QStringLiteral("%1 is not available (%2)")
                                        .arg(name(), toString(m_status).toLower()));
    m_incidentId = incidentId;
    m_status = VehicleStatus::Responding;
    startTrip(std::move(route), now);
}

void Vehicle::arrive()
{
    if (m_status != VehicleStatus::Responding)
        throw InvalidOperationError(QStringLiteral("%1 is not responding").arg(name()));
    m_status = VehicleStatus::AtScene;
    setPosition(destination());
}

void Vehicle::returnToBase(Route route, const SimTime& now)
{
    if (m_status != VehicleStatus::AtScene && m_status != VehicleStatus::Responding)
        throw InvalidOperationError(QStringLiteral("%1 is not deployed").arg(name()));
    // Start from wherever the vehicle is at this moment (it may still be en route).
    setPosition(positionAt(now.totalMinutes()));
    m_status = VehicleStatus::Returning;
    startTrip(std::move(route), now);
}

void Vehicle::finishReturn()
{
    if (m_status != VehicleStatus::Returning)
        throw InvalidOperationError(QStringLiteral("%1 is not returning").arg(name()));
    m_status = VehicleStatus::Available;
    m_incidentId.clear();
    setPosition(m_home);
}

QJsonObject Vehicle::toJson() const
{
    QJsonObject o = CityEntity::toJson();
    o[QStringLiteral("homeX")] = m_home.x();
    o[QStringLiteral("homeY")] = m_home.y();
    o[QStringLiteral("status")] = toString(m_status);
    o[QStringLiteral("incident")] = m_incidentId;
    QJsonArray route;
    for (const Point2D& p : m_route)
        route.append(QJsonArray{p.x(), p.y()});
    o[QStringLiteral("route")] = route;
    o[QStringLiteral("departedAt")] = m_departedAt.totalMinutes();
    o[QStringLiteral("eta")] = m_eta.totalMinutes();
    if (m_speedFactor != 1.0)
        o[QStringLiteral("speedFactor")] = m_speedFactor;
    return o;
}

void Vehicle::readVehicleState(const QJsonObject& o)
{
    m_status = vehicleStatusFromString(o.value(QStringLiteral("status")).toString(QStringLiteral("Available")));
    m_incidentId = o.value(QStringLiteral("incident")).toString();
    m_route.clear();
    for (const auto& v : o.value(QStringLiteral("route")).toArray()) {
        const QJsonArray pt = v.toArray();
        if (pt.size() != 2)
            throw PersistenceError(QStringLiteral("Vehicle %1 has an invalid route point").arg(id()));
        m_route.emplace_back(pt.at(0).toDouble(), pt.at(1).toDouble());
    }
    m_departedAt = SimTime(o.value(QStringLiteral("departedAt")).toInt());
    m_eta = SimTime(o.value(QStringLiteral("eta")).toInt());
    setSpeedFactor(o.value(QStringLiteral("speedFactor")).toDouble(1.0));
    setPosition(Point2D(o.value(QStringLiteral("x")).toDouble(m_home.x()),
                        o.value(QStringLiteral("y")).toDouble(m_home.y())));
}

} // namespace dr
