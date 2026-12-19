#pragma once
// Bridge between the QML presentation layer and the C++ simulation.
// Owns the SimulationEngine and the clock timers, exposes list models for the
// 3D scene and panels, and turns user requests into engine calls. Rule
// violations (exceptions) become an errorOccurred() signal for the UI.

#include "controllers/MapImportController.h"
#include "controllers/MapListModel.h"
#include "simulation/SimulationEngine.h"

#include <QElapsedTimer>
#include <QObject>
#include <QTimer>
#include <QUrl>
#include <QtQml/qqmlregistration.h>
#include <functional>

namespace dr::ui {

class SimulationController : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Created by main()")

    Q_PROPERTY(dr::ui::MapListModel* buildings READ buildings CONSTANT)
    Q_PROPERTY(dr::ui::MapListModel* roads READ roads CONSTANT)
    Q_PROPERTY(dr::ui::MapListModel* vehicles READ vehicles CONSTANT)
    Q_PROPERTY(dr::ui::MapListModel* incidents READ incidents CONSTANT)
    Q_PROPERTY(dr::ui::MapListModel* history READ history CONSTANT)
    Q_PROPERTY(QVariantMap scenery READ scenery NOTIFY sceneryChanged)
    // Extent of the current city in scene units plus map information:
    // {cx, cz, width, height, imported, name, crs, reference}
    Q_PROPERTY(QVariantMap world READ world NOTIFY sceneryChanged)
    Q_PROPERTY(dr::ui::MapImportController* mapImport READ mapImport CONSTANT)

    Q_PROPERTY(QString clockText READ clockText NOTIFY clockChanged)
    Q_PROPERTY(QString liveClockText READ liveClockText NOTIFY clockChanged)
    Q_PROPERTY(bool running READ running WRITE setRunning NOTIFY runningChanged)
    Q_PROPERTY(int speed READ speed WRITE setSpeed NOTIFY speedChanged)
    Q_PROPERTY(bool historical READ historical NOTIFY viewModeChanged)
    Q_PROPERTY(int historicalIndex READ historicalIndex NOTIFY viewModeChanged)
    Q_PROPERTY(int eventCount READ eventCount NOTIFY historyChanged)
    Q_PROPERTY(int openIncidentCount READ openIncidentCount NOTIFY cityChanged)
    Q_PROPERTY(QString selectedId READ selectedId WRITE select NOTIFY selectionChanged)
    Q_PROPERTY(QVariantMap selection READ selection NOTIFY selectionChanged)
    Q_PROPERTY(QString scenarioName READ scenarioName NOTIFY scenarioChanged)
    Q_PROPERTY(bool dirty READ dirty NOTIFY scenarioChanged)

public:
    explicit SimulationController(QObject* parent = nullptr);

    MapListModel* buildings() { return &m_buildings; }
    MapListModel* roads() { return &m_roads; }
    MapListModel* vehicles() { return &m_vehicles; }
    MapListModel* incidents() { return &m_incidents; }
    MapListModel* history() { return &m_history; }
    QVariantMap scenery() const { return m_scenery; }
    QVariantMap world() const;
    MapImportController* mapImport() { return &m_mapImport; }

    QString clockText() const;
    QString liveClockText() const;
    bool running() const { return m_running; }
    void setRunning(bool running);
    int speed() const { return m_speed; }
    void setSpeed(int speed);
    bool historical() const { return m_engine.isHistorical(); }
    int historicalIndex() const { return m_engine.historicalIndex(); }
    int eventCount() const { return int(m_engine.log().size()); }
    int openIncidentCount() const { return m_engine.displayedCity().openIncidentCount(); }
    QString selectedId() const { return m_selectedId; }
    QVariantMap selection() const { return m_selection; }
    QString scenarioName() const;
    bool dirty() const { return m_dirty; }

    SimulationEngine& engine() { return m_engine; }

    // Starts a new scenario on an imported city (called by MapImportController).
    void loadImportedCity(City city, const QString& sourceFile);

    // --- requests from QML (return false and emit errorOccurred on failure) ---
    Q_INVOKABLE void select(const QString& id);
    Q_INVOKABLE QVariantMap targetCheck(int incidentType, const QString& targetId) const;
    Q_INVOKABLE bool initiateIncident(int incidentType, const QString& targetId, int severity);
    Q_INVOKABLE QVariantList candidates(const QString& incidentId) const;
    Q_INVOKABLE bool dispatch(const QString& vehicleId, const QString& incidentId);
    Q_INVOKABLE bool resolve(const QString& incidentId);
    Q_INVOKABLE bool reconstruct(int eventIndex);
    Q_INVOKABLE void returnToLatest();
    Q_INVOKABLE void newScenario(); // built-in city
    Q_INVOKABLE void saveScenario(const QUrl& file);
    Q_INVOKABLE bool loadScenario(const QUrl& file);
    Q_INVOKABLE QVariantMap scenePositionOf(const QString& id) const;

signals:
    void sceneryChanged();
    void clockChanged();
    void runningChanged();
    void speedChanged();
    void viewModeChanged();
    void historyChanged();
    void cityChanged();
    void selectionChanged();
    void scenarioChanged();
    void errorOccurred(const QString& message);
    void notice(const QString& message);

private:
    bool guarded(const std::function<void()>& action);
    void refreshCity();
    void refreshVehicles();
    void refreshHistory();
    void refreshSelection();
    void rebuildScenery();
    double displayMinutes() const;

    SimulationEngine m_engine;
    MapImportController m_mapImport;
    MapListModel m_buildings;
    MapListModel m_roads;
    MapListModel m_vehicles;
    MapListModel m_incidents;
    MapListModel m_history;
    QVariantMap m_scenery;

    QTimer m_tick;          // advances the simulated clock (one minute per tick)
    QTimer m_frame;         // smooth vehicle movement between ticks (~30 Hz)
    QElapsedTimer m_sinceTick;
    bool m_running = true;
    int m_speed = 1;
    QString m_selectedId;
    QVariantMap m_selection;
    QString m_filePath;
    bool m_dirty = false;
};

} // namespace dr::ui
