#include "models/EmergencyVehicle.h"
#include "models/Exceptions.h"

namespace dr {

EmergencyVehicle::EmergencyVehicle(QString id, QString name, const Point2D& home, QString baseId)
    : Vehicle(std::move(id), std::move(name), home), m_baseId(std::move(baseId))
{
}

QJsonObject EmergencyVehicle::toJson() const
{
    QJsonObject o = Vehicle::toJson();
    o[QStringLiteral("class")] = className(); // virtual call picks the concrete name
    o[QStringLiteral("base")] = m_baseId;
    return o;
}

std::unique_ptr<EmergencyVehicle> EmergencyVehicle::fromJson(const QJsonObject& o)
{
    const QString cls = o.value(QStringLiteral("class")).toString();
    const QString id = o.value(QStringLiteral("id")).toString();
    const QString name = o.value(QStringLiteral("name")).toString();
    const QString base = o.value(QStringLiteral("base")).toString();
    const Point2D home(o.value(QStringLiteral("homeX")).toDouble(), o.value(QStringLiteral("homeY")).toDouble());

    std::unique_ptr<EmergencyVehicle> v;
    if (cls == QLatin1String("FireTruck"))
        v = std::make_unique<FireTruck>(id, name, home, base);
    else if (cls == QLatin1String("Ambulance"))
        v = std::make_unique<Ambulance>(id, name, home, base);
    else if (cls == QLatin1String("RepairCrew"))
        v = std::make_unique<RepairCrew>(id, name, home, base);
    else
        throw PersistenceError(QStringLiteral("Unknown vehicle class '%1'").arg(cls));
    v->readVehicleState(o);
    return v;
}

// --- FireTruck ----------------------------------------------------------------
FireTruck::FireTruck(QString id, QString name, const Point2D& home, QString baseId)
    : EmergencyVehicle(std::move(id), std::move(name), home, std::move(baseId))
{
}

ResponseRole FireTruck::roleFor(EventType t) const
{
    switch (t) {
    case EventType::Fire:     return ResponseRole::Primary;
    case EventType::Accident: return ResponseRole::Support; // extraction, spills
    default:                  return ResponseRole::None;
    }
}

std::unique_ptr<CityEntity> FireTruck::clone() const { return std::make_unique<FireTruck>(*this); }

// --- Ambulance ----------------------------------------------------------------
Ambulance::Ambulance(QString id, QString name, const Point2D& home, QString baseId)
    : EmergencyVehicle(std::move(id), std::move(name), home, std::move(baseId))
{
}

ResponseRole Ambulance::roleFor(EventType t) const
{
    switch (t) {
    case EventType::Accident: return ResponseRole::Primary;
    case EventType::Fire:     return ResponseRole::Support; // casualties
    default:                  return ResponseRole::None;
    }
}

std::unique_ptr<CityEntity> Ambulance::clone() const { return std::make_unique<Ambulance>(*this); }

// --- RepairCrew ---------------------------------------------------------------
RepairCrew::RepairCrew(QString id, QString name, const Point2D& home, QString baseId)
    : EmergencyVehicle(std::move(id), std::move(name), home, std::move(baseId))
{
}

ResponseRole RepairCrew::roleFor(EventType t) const
{
    return t == EventType::InfrastructureFailure ? ResponseRole::Primary : ResponseRole::None;
}

std::unique_ptr<CityEntity> RepairCrew::clone() const { return std::make_unique<RepairCrew>(*this); }

} // namespace dr
