#pragma once
// A vehicle that can travel in a straight line from its home base to a target.
// Still abstract: concrete vehicle types decide label, speed and cloning.

#include "core/CityEntity.h"
#include "core/SimTime.h"

namespace dr {

class Vehicle : public CityEntity {
public:
    EntityKind kind() const override { return EntityKind::Vehicle; }
    Condition condition() const override { return Condition::Normal; }
    QString statusSummary() const override;
    bool contains(const Point2D& p) const override { return distance(p, position()) <= 16.0; }
    QJsonObject toJson() const override;

    // World units travelled per simulated minute. Overridden per vehicle type.
    virtual double speed() const { return 70.0; }

    VehicleStatus status() const { return m_status; }
    bool isAvailable() const { return m_status == VehicleStatus::Available; }
    Point2D home() const { return m_home; }
    Point2D target() const { return m_target; }
    const QString& assignedIncident() const { return m_incidentId; }
    SimTime dispatchedAt() const { return m_dispatchedAt; }
    SimTime eta() const { return m_eta; }

    // Interpolated position while travelling (presentation helper; the model
    // position only changes on arrival or release).
    Point2D positionAt(const SimTime& now) const;

    void dispatch(const QString& incidentId, const Point2D& target, const SimTime& now);
    void arrive();
    void release(); // back to base and available

protected:
    Vehicle(QString id, QString name, const Point2D& home);
    void readVehicleState(const QJsonObject& o);

private:
    Point2D m_home;
    Point2D m_target;
    VehicleStatus m_status = VehicleStatus::Available;
    QString m_incidentId;
    SimTime m_dispatchedAt;
    SimTime m_eta;
};

} // namespace dr
