#pragma once
// Events produced by the emergency response: a unit is dispatched, it
// arrives on scene, and the incident is resolved.

#include "events/Event.h"

namespace dr {

class DispatchEvent final : public Event {
public:
    DispatchEvent(int seq, SimTime t, QString vehicleId, QString incidentId);

    EventType type() const override { return EventType::Dispatch; }
    QString targetId() const override { return m_vehicleId; }
    const QString& incidentId() const { return m_incidentId; }
    void apply(City& city) const override;
    QString describe(const City& city) const override;
    QJsonObject toJson() const override;

private:
    QString m_vehicleId;
    QString m_incidentId;
};

class ArrivalEvent final : public Event {
public:
    ArrivalEvent(int seq, SimTime t, QString vehicleId, QString incidentId);

    EventType type() const override { return EventType::Arrival; }
    QString targetId() const override { return m_vehicleId; }
    void apply(City& city) const override;
    QString describe(const City& city) const override;
    QJsonObject toJson() const override;

private:
    QString m_vehicleId;
    QString m_incidentId;
};

class ReturnEvent final : public Event {
public:
    ReturnEvent(int seq, SimTime t, QString vehicleId);

    EventType type() const override { return EventType::Return; }
    QString targetId() const override { return m_vehicleId; }
    void apply(City& city) const override;
    QString describe(const City& city) const override;
    QJsonObject toJson() const override;

private:
    QString m_vehicleId;
};

class ResolutionEvent final : public Event {
public:
    ResolutionEvent(int seq, SimTime t, QString incidentId, QString targetId);

    EventType type() const override { return EventType::Resolution; }
    QString targetId() const override { return m_targetId; }
    const QString& incidentId() const { return m_incidentId; }
    void apply(City& city) const override;
    QString describe(const City& city) const override;
    QJsonObject toJson() const override;

private:
    QString m_incidentId;
    QString m_targetId;
};

} // namespace dr
