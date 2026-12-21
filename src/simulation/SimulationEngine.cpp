#include "simulation/SimulationEngine.h"

#include "models/EmergencyVehicle.h"
#include "models/Exceptions.h"
#include "events/IncidentEvents.h"
#include "investigation/Investigation.h"
#include "events/ResponseEvents.h"

#include <algorithm>

namespace dr {

SimulationEngine::SimulationEngine(QObject* parent) : QObject(parent)
{
    newScenario(City::createDefault());
}

void SimulationEngine::newScenario(City initial)
{
    m_initial = std::move(initial);
    m_current = m_initial;
    m_log.clear();
    m_clock = SimTime::ScenarioStart;
    m_historical.reset();
    m_historicalIndex = -1;
    emit historyReset();
    emit viewModeChanged(false, -1);
    emit clockChanged(m_clock);
    emit cityChanged();
}

SimTime SimulationEngine::displayedTime() const
{
    if (m_historical && m_historicalIndex >= 0)
        return m_log.event(std::size_t(m_historicalIndex)).time();
    return m_clock;
}

void SimulationEngine::ensureLive() const
{
    if (isHistorical())
        throw InvalidOperationError(
            QStringLiteral("Return to the latest state before changing the simulation"));
}

void SimulationEngine::record(std::unique_ptr<Event> event)
{
    // Apply to a working copy first: if the rules reject the event, the
    // current city is left untouched (strong exception guarantee).
    // [CS-212: Exception handling] strong guarantee: apply to a copy, keep it only if no exception was thrown
    City working(m_current);
    event->apply(working);
    m_current = std::move(working);

    const QString description = event->describe(m_current);
    m_log.record(std::move(event), description);
    emit eventRecorded(int(m_log.size()) - 1);
    emit cityChanged();
}

QString SimulationEngine::initiateIncident(EventType type, const QString& targetId, int severity)
{
    ensureLive();
    if (!isIncidentType(type))
        throw InvalidOperationError(QStringLiteral("%1 is not an incident type").arg(toString(type)));

    const int incidentNumber = m_log.countOf(EventType::Fire) + m_log.countOf(EventType::Accident)
                             + m_log.countOf(EventType::InfrastructureFailure) + 1;
    const QString incidentId = QStringLiteral("INC-%1").arg(incidentNumber, 3, 10, QLatin1Char('0'));
    const int seq = m_log.nextSequence();

    std::unique_ptr<Event> event; // base-class pointer to a derived object
    switch (type) {
    case EventType::Fire:
        event = std::make_unique<FireEvent>(seq, m_clock, targetId, incidentId, severity);
        break;
    case EventType::Accident:
        event = std::make_unique<AccidentEvent>(seq, m_clock, targetId, incidentId, severity);
        break;
    default:
        event = std::make_unique<InfrastructureFailureEvent>(seq, m_clock, targetId, incidentId, severity);
        break;
    }
    record(std::move(event));
    return incidentId;
}

void SimulationEngine::dispatch(const QString& vehicleId, const QString& incidentId)
{
    ensureLive();
    record(std::make_unique<DispatchEvent>(m_log.nextSequence(), m_clock, vehicleId, incidentId));
}

void SimulationEngine::resolve(const QString& incidentId)
{
    ensureLive();
    const Incident* inc = m_current.incident(incidentId);
    if (!inc)
        throw InvalidTargetError(QStringLiteral("No incident with ID '%1'").arg(incidentId));
    record(std::make_unique<ResolutionEvent>(m_log.nextSequence(), m_clock, incidentId, inc->targetId()));
}

void SimulationEngine::advanceClock(int minutes)
{
    for (int i = 0; i < minutes; ++i) {
        ++m_clock; // overloaded prefix increment on SimTime
        processArrivals();
    }
    emit clockChanged(m_clock);
}

void SimulationEngine::processArrivals()
{
    // Collect first, then record: recording replaces m_current.
    std::vector<std::pair<QString, QString>> arrived;  // vehicle, incident
    std::vector<QString> returned;
    for (const EmergencyVehicle* v : m_current.all<EmergencyVehicle>()) {
        if (m_clock < v->eta())
            continue;
        if (v->status() == VehicleStatus::Responding)
            arrived.emplace_back(v->id(), v->assignedIncident());
        else if (v->status() == VehicleStatus::Returning)
            returned.push_back(v->id());
    }
    for (const auto& a : arrived)
        record(std::make_unique<ArrivalEvent>(m_log.nextSequence(), m_clock, a.first, a.second));
    for (const QString& id : returned)
        record(std::make_unique<ReturnEvent>(m_log.nextSequence(), m_clock, id));
}

std::vector<const EmergencyVehicle*> SimulationEngine::candidatesFor(const QString& incidentId) const
{
    std::vector<const EmergencyVehicle*> out;
    const Incident* inc = m_current.incident(incidentId);
    if (!inc || !inc->isOpen())
        return out;
    const CityEntity* target = m_current.find(inc->targetId());
    for (const EmergencyVehicle* v : m_current.all<EmergencyVehicle>())
        if (v->isAvailable() && v->canRespondTo(inc->type()))
            out.push_back(v);

    const EventType t = inc->type();
    std::sort(out.begin(), out.end(), [t, target](const EmergencyVehicle* a, const EmergencyVehicle* b) {
        const bool pa = a->roleFor(t) == ResponseRole::Primary;
        const bool pb = b->roleFor(t) == ResponseRole::Primary;
        if (pa != pb)
            return pa;
        if (!target)
            return a->id() < b->id();
        return distance(a->position(), target->position()) < distance(b->position(), target->position());
    });
    return out;
}

void SimulationEngine::reconstructAt(int eventIndex)
{
    if (eventIndex < 0 || eventIndex >= int(m_log.size()))
        throw InvalidOperationError(QStringLiteral("No event #%1 in the history").arg(eventIndex + 1));
    const Investigation investigation(m_initial, m_log);
    m_historical = investigation.reconstructAt(eventIndex);
    m_historicalIndex = eventIndex;
    emit viewModeChanged(true, eventIndex);
    emit cityChanged();
}

void SimulationEngine::returnToLatest()
{
    m_historical.reset();
    m_historicalIndex = -1;
    emit viewModeChanged(false, -1);
    emit cityChanged();
}

QJsonObject SimulationEngine::snapshotJson() const
{
    return m_current.toJson();
}

void SimulationEngine::restore(City initial, std::vector<std::unique_ptr<Event>> events, SimTime clock)
{
    // Rebuild into locals first so a bad file leaves the engine unchanged.
    City replay(initial);
    EventLogger log;
    for (auto& e : events) {
        e->apply(replay);
        const QString description = e->describe(replay);
        log.record(std::move(e), description);
    }
    if (!log.empty() && clock < log.entry(log.size() - 1).event->time())
        clock = log.entry(log.size() - 1).event->time();

    m_initial = std::move(initial);
    m_current = std::move(replay);
    m_log = std::move(log);
    m_clock = clock;
    m_historical.reset();
    m_historicalIndex = -1;
    emit historyReset();
    emit viewModeChanged(false, -1);
    emit clockChanged(m_clock);
    emit cityChanged();
}

} // namespace dr
