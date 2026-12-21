#pragma once
// Abstract base class of every recorded, state-changing event.
// An event knows how to apply itself to a City. Because apply() is
// deterministic and only depends on the event's own data, replaying the
// recorded events on the initial city rebuilds any earlier state.

#include "models/SimTime.h"
#include "models/Types.h"

#include <QJsonObject>
#include <QString>
#include <memory>

namespace dr {

class City;
class CityEntity;

class Event {
public:
    virtual ~Event() = default;

    int sequence() const { return m_sequence; }
    SimTime time() const { return m_time; }

    virtual EventType type() const = 0;
    virtual QString targetId() const = 0;              // the affected entity
    // [CS-212: const, this and static] a const member function: applying an event never changes the event
    virtual void apply(City& city) const = 0;          // throws SimulationError if invalid
    virtual QString describe(const City& city) const = 0;

    virtual QJsonObject toJson() const;
    static std::unique_ptr<Event> fromJson(const QJsonObject& obj); // factory

protected:
    Event(int sequence, SimTime time);

private:
    int m_sequence;
    SimTime m_time;
};

// Common base for the three incident types. apply() is a template method:
// shared validation lives here, the type-specific effect is a virtual hook.
class IncidentEvent : public Event {
public:
    QString targetId() const override { return m_targetId; }
    const QString& incidentId() const { return m_incidentId; }
    int severity() const { return m_severity; }

    // [CS-212: Polymorphism and abstract classes] template method: fixed algorithm with a virtual hook applyEffect()
    void apply(City& city) const final;
    QString describe(const City& city) const override;
    QJsonObject toJson() const override;

protected:
    IncidentEvent(int sequence, SimTime time, QString targetId, QString incidentId, int severity);

    virtual void applyEffect(CityEntity& target) const = 0;
    virtual QString effectText() const = 0; // e.g. "fire reported"

private:
    QString m_targetId;
    QString m_incidentId;
    int m_severity;
};

} // namespace dr
