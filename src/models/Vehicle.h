#pragma once
// A vehicle that drives along a route (polyline on the road network) from
// its home base to a target and back. Still abstract: concrete vehicle types
// decide label, speed and cloning.
//
// Movement is deterministic: the position at any simulated time is computed
// from the route, the departure time and the speed. Nothing depends on the
// real-time frame rate, so replaying events always gives the same positions.

#include "models/CityEntity.h"
#include "models/SimTime.h"

#include <vector>

namespace dr {

using Route = std::vector<Point2D>;

// [CS-212: Inheritance] CityEntity -> Vehicle
class Vehicle : public CityEntity {
public:
    EntityKind kind() const override { return EntityKind::Vehicle; }
    Condition condition() const override { return Condition::Normal; }
    QString statusSummary() const override;
    bool contains(const Point2D& p) const override { return distance(p, position()) <= 16.0; }
    QJsonObject toJson() const override;

    // World units travelled per simulated minute: the type's base speed
    // (virtual, overridden per vehicle type) times the city's travel scale.
    // [CS-212: Function overloading and overriding] virtual function with a default
    virtual double baseSpeed() const { return 70.0; }
    double speed() const { return baseSpeed() * m_speedFactor; }
    double speedFactor() const { return m_speedFactor; }
    // Larger imported maps use a factor > 1 so trips take a similar real time.
    void setSpeedFactor(double factor) { m_speedFactor = factor > 0.0 ? factor : 1.0; }

    VehicleStatus status() const { return m_status; }
    bool isAvailable() const { return m_status == VehicleStatus::Available; }
    bool isMoving() const;
    Point2D home() const { return m_home; }
    const Route& route() const { return m_route; }
    Point2D destination() const { return m_route.empty() ? position() : m_route.back(); }
    const QString& assignedIncident() const { return m_incidentId; }
    SimTime departedAt() const { return m_departedAt; }
    SimTime eta() const { return m_eta; }

    // Position and heading (degrees, 0 = +x axis) at a simulated time given
    // in fractional minutes. Used by the 3D view for smooth movement.
    Point2D positionAt(double minutes) const;
    double headingAt(double minutes) const;

    // State transitions (each throws InvalidOperationError when not allowed).
    void dispatch(const QString& incidentId, Route route, const SimTime& now); // Available -> Responding
    void arrive();                                                           // Responding -> AtScene
    void returnToBase(Route route, const SimTime& now);                      // AtScene/Responding -> Returning
    void finishReturn();                                                     // Returning -> Available

protected:
    // [CS-212: Inheritance] protected constructor, used only by derived classes
    Vehicle(QString id, QString name, const Point2D& home);
    void readVehicleState(const QJsonObject& o);

private:
    void startTrip(Route route, const SimTime& now);
    double routeLength() const;

    Point2D m_home;
    Route m_route;
    VehicleStatus m_status = VehicleStatus::Available;
    QString m_incidentId;
    SimTime m_departedAt;
    SimTime m_eta;
    double m_speedFactor = 1.0;
};

} // namespace dr
