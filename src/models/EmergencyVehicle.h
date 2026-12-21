#pragma once
// Emergency response units. EmergencyVehicle is abstract: each concrete unit
// overrides roleFor() to say which incidents it can handle (runtime
// polymorphism used by the dispatch and resolution rules).

#include "models/Vehicle.h"

namespace dr {

// [CS-212: Inheritance] Vehicle -> EmergencyVehicle
class EmergencyVehicle : public Vehicle {
public:
    // Primary responders can resolve an incident; support units only assist.
    // [CS-212: Polymorphism and abstract classes] each unit type answers differently
    virtual ResponseRole roleFor(EventType incidentType) const = 0;
    virtual QString className() const = 0;  // stable name used in JSON
    virtual QChar markerLetter() const = 0; // single letter drawn on the map

    bool canRespondTo(EventType incidentType) const
    {
        return roleFor(incidentType) != ResponseRole::None;
    }

    const QString& baseId() const { return m_baseId; }
    QJsonObject toJson() const override;

    static std::unique_ptr<EmergencyVehicle> fromJson(const QJsonObject& obj);

protected:
    EmergencyVehicle(QString id, QString name, const Point2D& home, QString baseId);

private:
    QString m_baseId; // building the unit is stationed at
};

// [CS-212: Inheritance] four levels: CityEntity -> Vehicle -> EmergencyVehicle -> FireTruck (final)
class FireTruck final : public EmergencyVehicle {
public:
    FireTruck(QString id, QString name, const Point2D& home, QString baseId);
    QString typeLabel() const override { return QStringLiteral("Fire Truck"); }
    ResponseRole roleFor(EventType t) const override;
    QString className() const override { return QStringLiteral("FireTruck"); }
    QChar markerLetter() const override { return QLatin1Char('F'); }
    // [CS-212: Function overloading and overriding] FireTruck overrides baseSpeed()
    double baseSpeed() const override { return 60.0; }
    std::unique_ptr<CityEntity> clone() const override;
};

class Ambulance final : public EmergencyVehicle {
public:
    Ambulance(QString id, QString name, const Point2D& home, QString baseId);
    QString typeLabel() const override { return QStringLiteral("Ambulance"); }
    ResponseRole roleFor(EventType t) const override;
    QString className() const override { return QStringLiteral("Ambulance"); }
    QChar markerLetter() const override { return QLatin1Char('A'); }
    double baseSpeed() const override { return 85.0; }
    std::unique_ptr<CityEntity> clone() const override;
};

class RepairCrew final : public EmergencyVehicle {
public:
    RepairCrew(QString id, QString name, const Point2D& home, QString baseId);
    QString typeLabel() const override { return QStringLiteral("Repair Crew"); }
    ResponseRole roleFor(EventType t) const override;
    QString className() const override { return QStringLiteral("RepairCrew"); }
    QChar markerLetter() const override { return QLatin1Char('R'); }
    double baseSpeed() const override { return 55.0; }
    std::unique_ptr<CityEntity> clone() const override;
};

} // namespace dr
