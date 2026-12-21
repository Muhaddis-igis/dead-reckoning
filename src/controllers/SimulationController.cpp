#include "controllers/SimulationController.h"

#include "controllers/CityScenery.h"
#include "controllers/EntityPresenter.h"
#include "models/Building.h"
#include "models/EmergencyVehicle.h"
#include "models/Exceptions.h"
#include "models/Road.h"
#include "persistence/ScenarioRepository.h"

#include <QFileInfo>
#include <QFutureWatcher>
#include <algorithm>

namespace dr::ui {

namespace {
const QStringList kBuildingRoles = {
    QStringLiteral("entityId"), QStringLiteral("name"), QStringLiteral("buildingType"), QStringLiteral("cx"),
    QStringLiteral("cz"), QStringLiteral("width"), QStringLiteral("depth"), QStringLiteral("height"),
    QStringLiteral("floors"), QStringLiteral("condition"), QStringLiteral("integrity"), QStringLiteral("isUtility"),
    QStringLiteral("service"), QStringLiteral("serviceOnline"), QStringLiteral("serviceRadius"),
    QStringLiteral("incidentType"), QStringLiteral("severity"), QStringLiteral("variant"), QStringLiteral("outline"),
    QStringLiteral("inner"), QStringLiteral("boxX"), QStringLiteral("boxZ")};
const QStringList kRoadRoles = {
    QStringLiteral("entityId"), QStringLiteral("name"), QStringLiteral("path"), QStringLiteral("mid"),
    QStringLiteral("startCap"), QStringLiteral("endCap"), QStringLiteral("length"), QStringLiteral("width"), QStringLiteral("lanes"),
    QStringLiteral("condition"), QStringLiteral("blocked"), QStringLiteral("incidentType")};
const QStringList kVehicleRoles = {
    QStringLiteral("entityId"), QStringLiteral("name"), QStringLiteral("vehicleClass"), QStringLiteral("typeLabel"),
    QStringLiteral("x"), QStringLiteral("z"), QStringLiteral("heading"), QStringLiteral("status"),
    QStringLiteral("moving"), QStringLiteral("incident"), QStringLiteral("eta"), QStringLiteral("route")};
const QStringList kIncidentRoles = {
    QStringLiteral("entityId"), QStringLiteral("type"), QStringLiteral("typeLabel"), QStringLiteral("targetId"),
    QStringLiteral("targetName"), QStringLiteral("targetKind"), QStringLiteral("severity"),
    QStringLiteral("severityLabel"), QStringLiteral("status"), QStringLiteral("responders"),
    QStringLiteral("started"), QStringLiteral("x"), QStringLiteral("z"), QStringLiteral("markerY")};
const QStringList kEventRoles = {
    QStringLiteral("seq"), QStringLiteral("eventIndex"), QStringLiteral("time"), QStringLiteral("type"),
    QStringLiteral("typeLabel"), QStringLiteral("targetId"), QStringLiteral("targetName"),
    QStringLiteral("description")};

EventType incidentTypeFromIndex(int i)
{
    switch (i) {
    case 0:  return EventType::Fire;
    case 1:  return EventType::Accident;
    default: return EventType::InfrastructureFailure;
    }
}
} // namespace

SimulationController::SimulationController(QObject* parent)
    : QObject(parent),
      m_mapImport(*this),
      m_buildings(kBuildingRoles, QStringLiteral("entityId")),
      m_roads(kRoadRoles, QStringLiteral("entityId")),
      m_vehicles(kVehicleRoles, QStringLiteral("entityId")),
      m_incidents(kIncidentRoles, QStringLiteral("entityId")),
      m_history(kEventRoles, QStringLiteral("seq"))
{
    // [CS-212: Event-driven programming] signal-slot connections
    connect(&m_engine, &SimulationEngine::cityChanged, this, &SimulationController::refreshCity);
    connect(&m_engine, &SimulationEngine::eventRecorded, this, [this] {
        m_dirty = true;
        refreshHistory();
        emit scenarioChanged();
    });
    connect(&m_engine, &SimulationEngine::historyReset, this, &SimulationController::refreshHistory);
    connect(&m_engine, &SimulationEngine::viewModeChanged, this, [this] {
        emit viewModeChanged();
        emit clockChanged();
    });
    connect(&m_engine, &SimulationEngine::clockChanged, this, &SimulationController::clockChanged);

    // [CS-212: Event-driven programming] QTimer event advances the simulated clock
    connect(&m_tick, &QTimer::timeout, this, [this] {
        m_sinceTick.restart();
        m_engine.advanceClock(1);
    });
    connect(&m_frame, &QTimer::timeout, this, [this] {
        refreshVehicles();
        if (m_selection.value(QStringLiteral("kind")).toString() == QLatin1String("Vehicle"))
            refreshSelection();
    });
    m_frame.start(33);
    m_sinceTick.start();
    setRunning(true);

    rebuildScenery();
    refreshCity();
    refreshHistory();
}

// --- state ----------------------------------------------------------------------

double SimulationController::displayMinutes() const
{
    if (m_engine.isHistorical())
        return m_engine.displayedTime().totalMinutes();
    double fraction = 0.0;
    if (m_running && m_tick.interval() > 0)
        fraction = std::min(0.999, double(m_sinceTick.elapsed()) / m_tick.interval());
    return m_engine.clock().totalMinutes() + fraction;
}

QString SimulationController::clockText() const
{
    return m_engine.displayedTime().toString();
}

QString SimulationController::liveClockText() const
{
    return m_engine.clock().toString();
}

QString SimulationController::scenarioName() const
{
    return m_filePath.isEmpty() ? tr("Unsaved scenario") : QFileInfo(m_filePath).fileName();
}

void SimulationController::setRunning(bool running)
{
    m_running = running;
    if (running) {
        m_tick.start(1000 / m_speed);
        m_sinceTick.restart();
    } else {
        m_tick.stop();
    }
    emit runningChanged();
}

void SimulationController::setSpeed(int speed)
{
    speed = std::clamp(speed, 1, 8);
    if (speed == m_speed)
        return;
    m_speed = speed;
    if (m_running)
        m_tick.start(1000 / m_speed);
    emit speedChanged();
}

void SimulationController::rebuildScenery()
{
    const CityScenery s = CityScenery::build(m_engine.initialCity());
    m_scenery = {
        {QStringLiteral("sidewalks"), s.sidewalks},   {QStringLiteral("intersections"), s.intersections},
        {QStringLiteral("crosswalks"), s.crosswalks}, {QStringLiteral("lamps"), s.lamps},
        {QStringLiteral("trees"), s.trees},           {QStringLiteral("parks"), s.parks},
        {QStringLiteral("benches"), s.benches},       {QStringLiteral("parkedCars"), s.parkedCars},
        {QStringLiteral("water"), s.water},
        {QStringLiteral("ground"), s.ground},       {QStringLiteral("land"), s.land},
    };
    emit sceneryChanged();
}

void SimulationController::refreshCity()
{
    const City& city = m_engine.displayedCity();
    QList<QVariantMap> rows;
    for (const Building* b : city.all<Building>())
        rows << EntityPresenter::buildingRow(*b, city);
    m_buildings.setRows(rows);

    rows.clear();
    for (const Road* r : city.all<Road>())
        rows << EntityPresenter::roadRow(*r, city);
    m_roads.setRows(rows);

    rows.clear();
    for (const Incident& i : city.incidents())
        if (i.isOpen())
            rows << EntityPresenter::incidentRow(i, city);
    m_incidents.setRows(rows);

    refreshVehicles();
    refreshSelection();
    emit cityChanged();
}

void SimulationController::refreshVehicles()
{
    const City& city = m_engine.displayedCity();
    const double minutes = displayMinutes();
    QList<QVariantMap> rows;
    for (const EmergencyVehicle* v : city.all<EmergencyVehicle>())
        rows << EntityPresenter::vehicleRow(*v, minutes);
    m_vehicles.setRows(rows);
}

void SimulationController::refreshHistory()
{
    QList<QVariantMap> rows;
    const City& city = m_engine.currentCity();
    for (std::size_t i = 0; i < m_engine.log().size(); ++i)
        rows << EntityPresenter::eventRow(m_engine.log().entry(i), int(i), city);
    m_history.setRows(rows);
    emit historyChanged();
}

void SimulationController::refreshSelection()
{
    m_selection = EntityPresenter::details(m_selectedId, m_engine.displayedCity(), displayMinutes());
    emit selectionChanged();
}

void SimulationController::select(const QString& id)
{
    m_selectedId = m_engine.displayedCity().find(id) ? id : QString();
    refreshSelection();
}

// --- actions ---------------------------------------------------------------------

// [CS-212: Exception handling] every user action runs in try/catch; the message goes to the interface
bool SimulationController::guarded(const std::function<void()>& action)
{
    try {
        action();
        return true;
    } catch (const SimulationError& e) { // InvalidTarget, InvalidOperation, Persistence
        emit errorOccurred(e.message());
    } catch (const std::exception& e) {
        emit errorOccurred(tr("Unexpected error: %1").arg(QString::fromLocal8Bit(e.what())));
    }
    return false;
}

QVariantMap SimulationController::targetCheck(int incidentType, const QString& targetId) const
{
    const EventType type = incidentTypeFromIndex(incidentType);
    const CityEntity* e = m_engine.displayedCity().find(targetId);
    QString message;
    bool valid = false;
    if (m_engine.isHistorical())
        message = tr("Historical view is read-only. Return to the latest state first.");
    else if (!e)
        message = tr("Select a target in the city.");
    else if (m_engine.displayedCity().openIncidentOn(targetId))
        message = tr("%1 already has an open incident.").arg(e->name());
    else if (e->acceptsIncident(type)) { // the entity decides (virtual call)
        valid = true;
        message = tr("%1 is a valid %2 target.").arg(e->name(), toString(type).toLower());
    } else
        message = tr("%1 (%2) cannot have a %3.").arg(e->name(), e->typeLabel(), toString(type).toLower());
    return {{QStringLiteral("valid"), valid}, {QStringLiteral("message"), message}};
}

bool SimulationController::initiateIncident(int incidentType, const QString& targetId, int severity)
{
    QString id;
    const bool ok = guarded([&] { id = m_engine.initiateIncident(incidentTypeFromIndex(incidentType), targetId, severity); });
    if (ok)
        emit notice(tr("%1 created. Choose a unit to dispatch.").arg(id));
    return ok;
}

QVariantList SimulationController::candidates(const QString& incidentId) const
{
    QVariantList out;
    if (m_engine.isHistorical())
        return out;
    const Incident* inc = m_engine.currentCity().incident(incidentId);
    if (!inc)
        return out;
    for (const EmergencyVehicle* v : m_engine.candidatesFor(incidentId))
        out.append(QVariantMap{{QStringLiteral("entityId"), v->id()},
                               {QStringLiteral("name"), v->name()},
                               {QStringLiteral("typeLabel"), v->typeLabel()},
                               {QStringLiteral("vehicleClass"), v->className()},
                               {QStringLiteral("role"), toString(v->roleFor(inc->type()))}});
    return out;
}

bool SimulationController::dispatch(const QString& vehicleId, const QString& incidentId)
{
    return guarded([&] { m_engine.dispatch(vehicleId, incidentId); });
}

bool SimulationController::resolve(const QString& incidentId)
{
    return guarded([&] { m_engine.resolve(incidentId); });
}

bool SimulationController::reconstruct(int eventIndex)
{
    return guarded([&] { m_engine.reconstructAt(eventIndex); });
}

void SimulationController::returnToLatest()
{
    m_engine.returnToLatest();
}

void SimulationController::newScenario()
{
    m_engine.newScenario(City::createDefault());
    m_filePath.clear();
    m_dirty = false;
    m_selectedId.clear();
    rebuildScenery();
    refreshCity();
    emit scenarioChanged();
}

QVariantMap SimulationController::world() const
{
    const City& city = m_engine.initialCity();
    const Rect2D& b = city.bounds();
    return {{QStringLiteral("cx"), EntityPresenter::sceneX(b.center().x())},
            {QStringLiteral("cz"), EntityPresenter::sceneZ(b.center().y())},
            {QStringLiteral("width"), b.width()},
            {QStringLiteral("height"), b.height()},
            {QStringLiteral("imported"), city.isImported()},
            {QStringLiteral("name"), city.name()},
            {QStringLiteral("crs"), city.frame().crsName()},
            {QStringLiteral("reference"), city.frame().describeReference()}};
}

void SimulationController::loadImportedCity(City city, const QString& sourceFile)
{
    m_engine.newScenario(std::move(city));
    m_filePath.clear();
    m_dirty = true; // not saved as a scenario yet
    m_selectedId.clear();
    rebuildScenery();
    refreshCity();
    emit scenarioChanged();
    emit notice(tr("Custom map loaded from %1").arg(sourceFile));
}

void SimulationController::saveScenario(const QUrl& file)
{
    const QString path = file.isLocalFile() ? file.toLocalFile() : file.toString();
    if (path.isEmpty())
        return;
    // Snapshot now, write the file on a worker thread (QtConcurrent).
    auto* watcher = new QFutureWatcher<SaveResult>(this);
    connect(watcher, &QFutureWatcher<SaveResult>::finished, this, [this, watcher] {
        const SaveResult r = watcher->result();
        watcher->deleteLater();
        if (!r.ok) {
            emit errorOccurred(tr("Could not save: %1").arg(r.error));
            return;
        }
        m_filePath = r.path;
        m_dirty = false;
        emit scenarioChanged();
        emit notice(tr("Scenario saved to %1").arg(QFileInfo(r.path).fileName()));
    });
    watcher->setFuture(ScenarioRepository::saveAsync(path, m_engine));
}

bool SimulationController::loadScenario(const QUrl& file)
{
    const QString path = file.isLocalFile() ? file.toLocalFile() : file.toString();
    if (!guarded([&] { ScenarioRepository::load(path, m_engine); }))
        return false;
    m_filePath = path;
    m_dirty = false;
    m_selectedId.clear();
    rebuildScenery();
    refreshCity();
    emit scenarioChanged();
    emit notice(tr("Loaded %1: %2 events replayed").arg(QFileInfo(path).fileName()).arg(m_engine.log().size()));
    return true;
}

QVariantMap SimulationController::scenePositionOf(const QString& id) const
{
    const City& city = m_engine.displayedCity();
    Point2D p;
    if (const auto* v = city.findAs<Vehicle>(id))
        p = v->positionAt(displayMinutes());
    else if (const CityEntity* e = city.find(id))
        p = e->position();
    else if (const Incident* inc = city.incident(id); inc && city.find(inc->targetId()))
        p = city.find(inc->targetId())->position();
    else
        return {};
    return {{QStringLiteral("x"), EntityPresenter::sceneX(p.x())}, {QStringLiteral("z"), EntityPresenter::sceneZ(p.y())}};
}

} // namespace dr::ui
