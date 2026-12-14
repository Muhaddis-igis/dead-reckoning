#include "ui/MainWindow.h"

#include "core/Exceptions.h"
#include "core/SimulationEngine.h"
#include "data/ScenarioRepository.h"
#include "ui/CityView.h"
#include "ui/EntityInfoPanel.h"
#include "ui/EventHistoryPanel.h"
#include "ui/IncidentPanel.h"

#include <QApplication>
#include <QCloseEvent>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QFutureWatcher>
#include <QLabel>
#include <QMenuBar>
#include <QMessageBox>
#include <QSplitter>
#include <QStandardPaths>
#include <QStatusBar>
#include <QVBoxLayout>

namespace dr::ui {

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent)
{
    m_engine = new SimulationEngine(this); // parent takes ownership (destroyed with the window)

    m_view = new CityView(*m_engine);
    m_incidents = new IncidentPanel(*m_engine);
    m_info = new EntityInfoPanel(*m_engine);
    m_history = new EventHistoryPanel(*m_engine);

    auto* top = new QSplitter(Qt::Horizontal);
    top->addWidget(m_incidents);
    top->addWidget(m_view);
    top->addWidget(m_info);
    top->setStretchFactor(0, 0);
    top->setStretchFactor(1, 1);
    top->setStretchFactor(2, 0);
    top->setChildrenCollapsible(false);

    auto* outer = new QSplitter(Qt::Vertical);
    outer->addWidget(top);
    outer->addWidget(m_history);
    outer->setStretchFactor(0, 3);
    outer->setStretchFactor(1, 1);
    outer->setSizes({620, 250});
    outer->setChildrenCollapsible(false);

    auto* central = new QWidget;
    central->setObjectName(QStringLiteral("central"));
    auto* layout = new QVBoxLayout(central);
    layout->setContentsMargins(8, 8, 8, 4);
    layout->addWidget(outer);
    setCentralWidget(central);

    m_status = new QLabel;
    statusBar()->addPermanentWidget(m_status);

    buildMenus();
    connectEngine();

    connect(&m_clockTimer, &QTimer::timeout, this, [this] { m_engine->advanceClock(1); });
    setClockRunning(true);

    resize(1480, 920);
    updateTitle();
    statusBar()->showMessage(tr("Select a building or road on the map, choose an incident type and initiate it."), 8000);
}

MainWindow::~MainWindow() = default;

void MainWindow::buildMenus()
{
    QMenu* file = menuBar()->addMenu(tr("&File"));
    file->addAction(tr("&New scenario"), QKeySequence::New, this, &MainWindow::newScenario);
    file->addAction(tr("&Open scenario..."), QKeySequence::Open, this, &MainWindow::openScenario);
    file->addAction(tr("&Save scenario"), QKeySequence::Save, this, &MainWindow::saveScenario);
    file->addAction(tr("Save scenario &as..."), QKeySequence::SaveAs, this, &MainWindow::saveScenarioAs);
    file->addSeparator();
    file->addAction(tr("E&xit"), QKeySequence::Quit, this, &QWidget::close);

    QMenu* sim = menuBar()->addMenu(tr("&Simulation"));
    QAction* run = sim->addAction(tr("Run / pause clock"), this, [this] {
        setClockRunning(!m_clockTimer.isActive());
    });
    run->setShortcut(Qt::Key_Space);
    sim->addAction(tr("Advance 5 minutes"), QKeySequence(Qt::CTRL | Qt::Key_Right), this,
                   [this] { m_engine->advanceClock(5); });
    sim->addSeparator();
    sim->addAction(tr("Return to latest state"), QKeySequence(Qt::Key_Escape), this,
                   [this] { m_engine->returnToLatest(); });

    QMenu* help = menuBar()->addMenu(tr("&Help"));
    help->addAction(tr("&About DEAD RECKONING"), this, [this] {
        QMessageBox::about(
            this, tr("About DEAD RECKONING"),
            tr("<h3>DEAD RECKONING</h3>"
               "<p>An object-oriented urban incident simulation and reconstruction system.</p>"
               "<p>CS-212 Object-Oriented Programming, NUST IGIS. C++17, Qt %1.</p>"
               "<p><b>How to use:</b> click a building or road, choose an incident and initiate it. "
               "Select the incident and an emergency unit to dispatch it. Once a primary unit is on scene, "
               "resolve the incident. Double-click any event in the history to reconstruct the city at "
               "that moment.</p>")
                .arg(QLatin1String(qVersion())));
    });
}

void MainWindow::connectEngine()
{
    SimulationEngine* e = m_engine;
    connect(e, &SimulationEngine::cityChanged, m_incidents, &IncidentPanel::refresh);
    connect(e, &SimulationEngine::cityChanged, m_info, &EntityInfoPanel::refresh);
    connect(e, &SimulationEngine::cityChanged, this, &MainWindow::updateTitle);
    connect(e, &SimulationEngine::eventRecorded, m_history, &EventHistoryPanel::appendEvent);
    connect(e, &SimulationEngine::eventRecorded, this, [this] { m_dirty = true; updateTitle(); });
    connect(e, &SimulationEngine::historyReset, m_history, &EventHistoryPanel::rebuild);
    connect(e, &SimulationEngine::clockChanged, m_history, &EventHistoryPanel::updateClock);
    connect(e, &SimulationEngine::viewModeChanged, m_history, &EventHistoryPanel::setViewMode);
    connect(e, &SimulationEngine::viewModeChanged, this, [this](bool historical, int index) {
        m_incidents->setLiveMode(!historical);
        if (historical)
            statusBar()->showMessage(tr("Viewing the city reconstructed after event #%1. "
                                        "The live simulation continues; press Esc to return.").arg(index + 1));
        else
            statusBar()->showMessage(tr("Showing the latest simulation state."), 4000);
    });

    connect(m_view, &CityView::entitySelected, this, &MainWindow::selectEntity);
    connect(m_incidents, &IncidentPanel::entityFocusRequested, this, &MainWindow::selectEntity);

    connect(m_incidents, &IncidentPanel::initiateRequested, this,
            [this](EventType type, const QString& target, int severity) {
                guarded(tr("Initiate incident"), [&] {
                    const QString id = m_engine->initiateIncident(type, target, severity);
                    statusBar()->showMessage(tr("%1 created. Select it and dispatch a unit.").arg(id), 6000);
                });
            });
    connect(m_incidents, &IncidentPanel::dispatchRequested, this,
            [this](const QString& vehicle, const QString& incident) {
                guarded(tr("Dispatch unit"), [&] { m_engine->dispatch(vehicle, incident); });
            });
    connect(m_incidents, &IncidentPanel::resolveRequested, this, [this](const QString& incident) {
        guarded(tr("Resolve incident"), [&] { m_engine->resolve(incident); });
    });
    connect(m_history, &EventHistoryPanel::reconstructRequested, this, [this](int index) {
        guarded(tr("Reconstruct"), [&] { m_engine->reconstructAt(index); });
    });
    connect(m_history, &EventHistoryPanel::returnToLatestRequested, m_engine, &SimulationEngine::returnToLatest);
    connect(m_history, &EventHistoryPanel::clockRunningChanged, this, &MainWindow::setClockRunning);
}

bool MainWindow::guarded(const QString& what, const std::function<void()>& action)
{
    try {
        action();
        return true;
    } catch (const InvalidTargetError& e) {
        QMessageBox::warning(this, what, tr("Invalid target.\n\n%1").arg(e.message()));
    } catch (const SimulationError& e) { // base class catches the remaining subclasses
        QMessageBox::warning(this, what, e.message());
    } catch (const std::exception& e) {
        QMessageBox::critical(this, what, tr("Unexpected error: %1").arg(QString::fromLocal8Bit(e.what())));
    }
    return false;
}

void MainWindow::selectEntity(const QString& id)
{
    m_selectedId = id;
    m_view->setSelectedId(id);
    m_info->showEntity(id);
    m_incidents->setSelectedEntity(id);
}

void MainWindow::setClockRunning(bool running)
{
    if (running)
        m_clockTimer.start(1000); // 1 simulated minute per real second
    else
        m_clockTimer.stop();
    m_history->setClockRunning(running);
}

void MainWindow::updateTitle()
{
    const QString file = m_filePath.isEmpty() ? tr("unsaved scenario") : QFileInfo(m_filePath).fileName();
    setWindowTitle(tr("DEAD RECKONING - Urban Incident Simulation  [%1%2]").arg(file, m_dirty ? QStringLiteral(" *") : QString()));
    const City& city = m_engine->currentCity();
    m_status->setText(tr("Events: %1   Open incidents: %2   Entities: %3")
                          .arg(m_engine->log().size())
                          .arg(city.openIncidentCount())
                          .arg(city.entityCount()));
}

void MainWindow::newScenario()
{
    if (m_dirty && QMessageBox::question(this, tr("New scenario"),
                                         tr("Discard the current scenario and start again?")) != QMessageBox::Yes)
        return;
    m_engine->newScenario(City::createDefault());
    m_filePath.clear();
    m_dirty = false;
    selectEntity(QString());
    updateTitle();
}

void MainWindow::openScenario()
{
    const QString dir = m_filePath.isEmpty()
                            ? QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation)
                            : QFileInfo(m_filePath).absolutePath();
    const QString path = QFileDialog::getOpenFileName(this, tr("Open scenario"), dir,
                                                      tr("DEAD RECKONING scenario (*.json);;All files (*)"));
    if (path.isEmpty())
        return;
    if (guarded(tr("Open scenario"), [&] { ScenarioRepository::load(path, *m_engine); })) {
        m_filePath = path;
        m_dirty = false;
        selectEntity(QString());
        updateTitle();
        statusBar()->showMessage(tr("Loaded %1 (%2 events replayed)").arg(QFileInfo(path).fileName())
                                     .arg(m_engine->log().size()), 6000);
    }
}

bool MainWindow::saveScenario()
{
    return m_filePath.isEmpty() ? saveScenarioAs() : saveTo(m_filePath);
}

bool MainWindow::saveScenarioAs()
{
    const QString suggested = m_filePath.isEmpty()
        ? QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) + QStringLiteral("/scenario.json")
        : m_filePath;
    const QString path = QFileDialog::getSaveFileName(this, tr("Save scenario"), suggested,
                                                      tr("DEAD RECKONING scenario (*.json)"));
    return !path.isEmpty() && saveTo(path);
}

bool MainWindow::saveTo(const QString& path)
{
    // The JSON snapshot is taken now; the file is written on a worker thread.
    auto* watcher = new QFutureWatcher<SaveResult>(this);
    connect(watcher, &QFutureWatcher<SaveResult>::finished, this, [this, watcher] {
        const SaveResult r = watcher->result();
        watcher->deleteLater();
        if (r.ok) {
            m_filePath = r.path;
            m_dirty = false;
            updateTitle();
            statusBar()->showMessage(tr("Saved %1").arg(QDir::toNativeSeparators(r.path)), 6000);
        } else {
            QMessageBox::warning(this, tr("Save scenario"), tr("Could not save:\n%1").arg(r.error));
        }
    });
    statusBar()->showMessage(tr("Saving..."));
    watcher->setFuture(ScenarioRepository::saveAsync(path, *m_engine));
    return true;
}

void MainWindow::closeEvent(QCloseEvent* event)
{
    if (!m_dirty) {
        event->accept();
        return;
    }
    const auto answer = QMessageBox::question(this, tr("Exit"), tr("Save the scenario before closing?"),
                                              QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);
    if (answer == QMessageBox::Cancel) {
        event->ignore();
        return;
    }
    if (answer == QMessageBox::Save) {
        QString path = m_filePath;
        if (path.isEmpty())
            path = QFileDialog::getSaveFileName(this, tr("Save scenario"), QString(),
                                                tr("DEAD RECKONING scenario (*.json)"));
        if (path.isEmpty()) {
            event->ignore();
            return;
        }
        // Synchronous save here: the window is about to close.
        const SaveResult r = ScenarioRepository::save(path, ScenarioRepository::toDocument(*m_engine));
        if (!r.ok) {
            QMessageBox::warning(this, tr("Save scenario"), tr("Could not save:\n%1").arg(r.error));
            event->ignore();
            return;
        }
    }
    event->accept();
}

} // namespace dr::ui
