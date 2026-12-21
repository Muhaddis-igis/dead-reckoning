#pragma once
// Controls the simulation: owns the initial and current city, the event log
// and the clock. Every state change goes through record(), so the GUI never
// edits entities directly. Notifies the GUI with Qt signals.

#include "models/City.h"
#include "simulation/EventLogger.h"

#include <QObject>
#include <optional>

namespace dr {

class EmergencyVehicle;
class ScenarioRepository;

class SimulationEngine : public QObject {
    Q_OBJECT
public:
    explicit SimulationEngine(QObject* parent = nullptr);

    // [CS-212: Objects as arguments and return values] a City object passed by value, then moved in
    void newScenario(City initial); // object passed by value, then moved in

    // --- state ------------------------------------------------------------
    const City& initialCity() const { return m_initial; }
    const City& currentCity() const { return m_current; }
    const City& displayedCity() const { return m_historical ? *m_historical : m_current; }
    const EventLogger& log() const { return m_log; }
    SimTime clock() const { return m_clock; }
    SimTime displayedTime() const;
    bool isHistorical() const { return m_historical.has_value(); }
    int historicalIndex() const { return m_historicalIndex; }

    // --- user actions (throw SimulationError subclasses when invalid) -----
    // [CS-212: Arrays, strings and functions] default argument and const reference parameter
    QString initiateIncident(EventType type, const QString& targetId, int severity = 2);
    void dispatch(const QString& vehicleId, const QString& incidentId);
    void resolve(const QString& incidentId);
    void advanceClock(int minutes = 1);

    // Units that could respond to an incident, primary responders first.
    std::vector<const EmergencyVehicle*> candidatesFor(const QString& incidentId) const;

    // --- investigation ------------------------------------------------------
    void reconstructAt(int eventIndex);
    void returnToLatest();

    QJsonObject snapshotJson() const;

// [CS-212: Event-driven programming] signals tell the interface that the model changed
signals:
    void cityChanged();
    void eventRecorded(int index);
    void historyReset();
    void clockChanged(dr::SimTime time);
    void viewModeChanged(bool historical, int eventIndex);

private:
    // ScenarioRepository restores a loaded scenario through restore();
    // the friend declaration keeps restore() out of the public interface.
    // [CS-212: Friend functions and friend classes] friend class: only the repository may call restore()
    friend class ScenarioRepository;
    void restore(City initial, std::vector<std::unique_ptr<Event>> events, SimTime clock);

    void record(std::unique_ptr<Event> event);
    void ensureLive() const;
    void processArrivals();

    // [CS-212: Composition] the engine is composed of two cities, the event log and the clock
    City m_initial;
    City m_current;
    EventLogger m_log;
    SimTime m_clock = SimTime::ScenarioStart;
    // [CS-212: Advanced topics] std::optional: a historical city exists only while one is shown
    std::optional<City> m_historical;
    int m_historicalIndex = -1;
};

} // namespace dr
