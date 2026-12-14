// DEAD RECKONING - application entry point.
//
// Optional:  DeadReckoning --capture <folder>
// runs a short scripted session (fire, dispatch, accident, failure,
// resolution, reconstruction), saves window screenshots and a scenario file
// into <folder>, then exits. Used for documentation and as a smoke test.

#include "core/SimulationEngine.h"
#include "data/ScenarioRepository.h"
#include "ui/MainWindow.h"
#include "ui/Theme.h"

#include <QApplication>
#include <QDir>
#include <QThread>

namespace {

void settle(int ms = 150)
{
    for (int i = 0; i < ms / 10; ++i) {
        QApplication::processEvents();
        QThread::msleep(10);
    }
}

int runCapture(dr::ui::MainWindow& w, const QString& folder)
{
    using dr::EventType;
    QDir().mkpath(folder);
    auto shot = [&](const char* name) {
        settle();
        w.grab().save(QDir(folder).filePath(QLatin1String(name)));
    };
    dr::SimulationEngine& e = w.engine();
    w.setClockRunning(false);

    w.selectEntity(QStringLiteral("B-05"));
    shot("01_city_overview.png");

    const QString fire = e.initiateIncident(EventType::Fire, QStringLiteral("B-04"), 3);
    w.selectEntity(QStringLiteral("B-04"));
    shot("02_fire_incident.png");

    e.advanceClock(1);
    e.dispatch(QStringLiteral("V-F1"), fire);
    e.dispatch(QStringLiteral("V-A1"), fire);
    e.advanceClock(2);
    w.selectEntity(QStringLiteral("V-F1"));
    shot("03_units_dispatched.png");

    const QString acc = e.initiateIncident(EventType::Accident, QStringLiteral("R-13"), 2);
    e.advanceClock(1);
    const QString fail = e.initiateIncident(EventType::InfrastructureFailure, QStringLiteral("U-01"), 2);
    e.dispatch(QStringLiteral("V-R1"), fail);
    e.dispatch(QStringLiteral("V-A2"), acc);
    e.advanceClock(4);
    e.resolve(fire);
    e.advanceClock(2);
    w.selectEntity(QStringLiteral("U-01"));
    shot("04_multiple_incidents.png");

    e.reconstructAt(1);
    w.selectEntity(QStringLiteral("B-04"));
    shot("05_historical_reconstruction.png");

    e.returnToLatest();
    w.selectEntity(QStringLiteral("R-13"));
    shot("06_latest_state.png");

    const auto saved = dr::ScenarioRepository::save(QDir(folder).filePath(QStringLiteral("demo_scenario.json")),
                                                    dr::ScenarioRepository::toDocument(e));
    return saved.ok ? 0 : 2;
}

} // namespace

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("DEAD RECKONING"));
    QApplication::setOrganizationName(QStringLiteral("NUST IGIS CS-212"));
    dr::ui::theme::apply(app);

    dr::ui::MainWindow window;
    const QStringList args = QApplication::arguments();
    const int captureAt = int(args.indexOf(QStringLiteral("--capture")));
    if (captureAt >= 0 && captureAt + 1 < args.size()) {
        window.resize(1600, 960);
        window.show();
        return runCapture(window, args.at(captureAt + 1));
    }
    window.show();
    return app.exec();
}
