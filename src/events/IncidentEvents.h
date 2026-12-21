#pragma once
// Concrete incident events. Each overrides the effect it has on its target.

#include "events/Event.h"

namespace dr {

// [CS-212: Inheritance] Event -> IncidentEvent -> FireEvent
class FireEvent final : public IncidentEvent {
public:
    FireEvent(int seq, SimTime t, QString buildingId, QString incidentId, int severity)
        : IncidentEvent(seq, t, std::move(buildingId), std::move(incidentId), severity) {}
    EventType type() const override { return EventType::Fire; }

protected:
    void applyEffect(CityEntity& target) const override;    // building ignites
    QString effectText() const override { return QStringLiteral("fire reported"); }
};

class AccidentEvent final : public IncidentEvent {
public:
    AccidentEvent(int seq, SimTime t, QString roadId, QString incidentId, int severity)
        : IncidentEvent(seq, t, std::move(roadId), std::move(incidentId), severity) {}
    EventType type() const override { return EventType::Accident; }

protected:
    void applyEffect(CityEntity& target) const override;    // road blocked
    QString effectText() const override { return QStringLiteral("road accident"); }
};

class InfrastructureFailureEvent final : public IncidentEvent {
public:
    InfrastructureFailureEvent(int seq, SimTime t, QString utilityId, QString incidentId, int severity)
        : IncidentEvent(seq, t, std::move(utilityId), std::move(incidentId), severity) {}
    EventType type() const override { return EventType::InfrastructureFailure; }

protected:
    void applyEffect(CityEntity& target) const override;    // utility goes offline
    QString effectText() const override { return QStringLiteral("infrastructure failure"); }
};

} // namespace dr
