#include "core/Vehicle.h"
#include "core/Exceptions.h"

#include <algorithm>
#include <cmath>

namespace dr {

Vehicle::Vehicle(QString id, QString name, const Point2D& home)
    : CityEntity(std::move(id), std::move(name), home), m_home(home), m_target(home)
{
}

QString Vehicle::statusSummary() const
{
    if (m_status == VehicleStatus::Available)
        return QStringLiteral("%1 - Available at base").arg(typeLabel());
    return QStringLiteral("%1 - %2 (%3)").arg(typeLabel(), toString(m_status), m_incidentId);
}

Point2D Vehicle::positionAt(const SimTime& now) const
{
    if (m_status != VehicleStatus::Dispatched)
        return position();
    const int total = m_eta - m_dispatchedAt;
    if (total <= 0)
        return m_target;
    const double t = std::clamp(double(now - m_dispatchedAt) / total, 0.0, 1.0);
    return m_home + (m_target - m_home) * t;
}

void Vehicle::dispatch(const QString& incidentId, const Point2D& target, const SimTime& now)
{
    if (!isAvailable())
        throw InvalidOperationError(QStringLiteral("%1 is not available").arg(name()));
    m_status = VehicleStatus::Dispatched;
    m_incidentId = incidentId;
    m_target = target;
    m_dispatchedAt = now;
    const int minutes = std::max(1, int(std::ceil(distance(m_home, target) / speed())));
    m_eta = now + minutes;
}

void Vehicle::arrive()
{
    if (m_status != VehicleStatus::Dispatched)
        throw InvalidOperationError(QStringLiteral("%1 is not en route").arg(name()));
    m_status = VehicleStatus::OnScene;
    setPosition(m_target);
}

void Vehicle::release()
{
    m_status = VehicleStatus::Available;
    m_incidentId.clear();
    m_target = m_home;
    setPosition(m_home);
}

QJsonObject Vehicle::toJson() const
{
    QJsonObject o = CityEntity::toJson();
    o[QStringLiteral("homeX")] = m_home.x();
    o[QStringLiteral("homeY")] = m_home.y();
    o[QStringLiteral("status")] = toString(m_status);
    o[QStringLiteral("incident")] = m_incidentId;
    o[QStringLiteral("targetX")] = m_target.x();
    o[QStringLiteral("targetY")] = m_target.y();
    o[QStringLiteral("dispatchedAt")] = m_dispatchedAt.totalMinutes();
    o[QStringLiteral("eta")] = m_eta.totalMinutes();
    return o;
}

void Vehicle::readVehicleState(const QJsonObject& o)
{
    m_status = vehicleStatusFromString(o.value(QStringLiteral("status")).toString(QStringLiteral("Available")));
    m_incidentId = o.value(QStringLiteral("incident")).toString();
    m_target = Point2D(o.value(QStringLiteral("targetX")).toDouble(m_home.x()),
                       o.value(QStringLiteral("targetY")).toDouble(m_home.y()));
    m_dispatchedAt = SimTime(o.value(QStringLiteral("dispatchedAt")).toInt());
    m_eta = SimTime(o.value(QStringLiteral("eta")).toInt());
    setPosition(Point2D(o.value(QStringLiteral("x")).toDouble(m_home.x()),
                        o.value(QStringLiteral("y")).toDouble(m_home.y())));
}

} // namespace dr
