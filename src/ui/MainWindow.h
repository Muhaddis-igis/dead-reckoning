#pragma once
// Main window: assembles the panels around the city canvas and connects GUI
// signals to SimulationEngine actions. Simulation rules live in the engine;
// this class only forwards requests and reports errors.

#include <QMainWindow>
#include <QTimer>
#include <functional>

class QLabel;

namespace dr {
class SimulationEngine;
}

namespace dr::ui {

class CityView;
class EntityInfoPanel;
class EventHistoryPanel;
class IncidentPanel;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

    SimulationEngine& engine() { return *m_engine; }

public slots:
    void selectEntity(const QString& id);
    void newScenario();
    void openScenario();
    bool saveScenario();
    bool saveScenarioAs();
    void setClockRunning(bool running);

protected:
    void closeEvent(QCloseEvent* event) override;

private:
    void buildMenus();
    void connectEngine();
    void updateTitle();
    // Runs an engine action and turns rule violations into a message box.
    bool guarded(const QString& what, const std::function<void()>& action);
    bool saveTo(const QString& path);

    SimulationEngine* m_engine = nullptr; // owned through QObject parent
    CityView* m_view = nullptr;
    IncidentPanel* m_incidents = nullptr;
    EntityInfoPanel* m_info = nullptr;
    EventHistoryPanel* m_history = nullptr;
    QLabel* m_status = nullptr;
    QTimer m_clockTimer;
    QString m_selectedId;
    QString m_filePath;
    bool m_dirty = false;
};

} // namespace dr::ui
