// DEAD RECKONING - application entry point.
//
// Optional:  DeadReckoning --capture <folder>
// plays a short scripted session (fire, dispatch, accident, failure,
// resolution, reconstruction), saves window screenshots and a scenario file
// into <folder>, then exits. Used for documentation and as a smoke test.

#include "controllers/SimulationController.h"
#include "persistence/ScenarioRepository.h"

#include <QDir>
#include <QElapsedTimer>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QtQuick3D/qquick3d.h>

namespace {

void wait(int ms)
{
    QElapsedTimer t;
    t.start();
    while (t.elapsed() < ms)
        QGuiApplication::processEvents(QEventLoop::AllEvents, 20);
}

QObject* sceneRig(QQuickWindow* window)
{
    QObject* scene = window->property("scene").value<QObject*>();
    return scene ? scene->property("rig").value<QObject*>() : nullptr;
}

void setCamera(QQuickWindow* window, double yaw, double pitch, double distance, double x, double z)
{
    if (QObject* rig = sceneRig(window)) {
        rig->setProperty("yaw", yaw);
        rig->setProperty("pitch", pitch);
        rig->setProperty("distance", distance);
        rig->setProperty("targetX", x);
        rig->setProperty("targetZ", z);
    }
}

int runCapture(QQuickWindow* window, dr::ui::SimulationController& c, const QString& folder)
{
    using dr::EventType;
    QDir().mkpath(folder);
    auto shot = [&](const char* name, int settleMs = 1600) {
        wait(settleMs);
        window->grabWindow().save(QDir(folder).filePath(QLatin1String(name)));
    };
    dr::SimulationEngine& e = c.engine();
    c.setRunning(false);

    setCamera(window, -18, -50, 1500, 0, 30);
    c.select(QStringLiteral("B-05"));
    shot("01_city_overview.png", 2500);

    const QString fire = e.initiateIncident(EventType::Fire, QStringLiteral("B-04"), 3);
    c.select(QStringLiteral("B-04"));
    setCamera(window, -35, -32, 520, -355, -60);
    shot("02_fire_incident.png", 2600);

    e.advanceClock(1);
    e.dispatch(QStringLiteral("V-F1"), fire);
    e.dispatch(QStringLiteral("V-A1"), fire);
    e.advanceClock(2);
    c.select(QStringLiteral("V-F1"));
    setCamera(window, -10, -55, 900, -250, -40);
    shot("03_units_dispatched.png");

    // Scene-only render (panels hidden) for the presentation cover.
    window->setProperty("chrome", false);
    c.select(QString());
    setCamera(window, -28, -28, 760, -470, -60); // fire on B-04 sits right of centre
    shot("00_scene_cover.png", 2400);
    window->setProperty("chrome", true);

    const QString acc = e.initiateIncident(EventType::Accident, QStringLiteral("R-13"), 2);
    e.advanceClock(1);
    const QString fail = e.initiateIncident(EventType::InfrastructureFailure, QStringLiteral("U-01"), 2);
    e.dispatch(QStringLiteral("V-R1"), fail);
    e.dispatch(QStringLiteral("V-A2"), acc);
    e.advanceClock(8);
    e.resolve(fire);
    e.advanceClock(2);
    c.select(QStringLiteral("U-01"));
    setCamera(window, -25, -46, 1250, 40, 10);
    shot("04_multiple_incidents.png", 2200);

    setCamera(window, 20, -38, 560, -240, 230);
    c.select(QStringLiteral("R-13"));
    shot("05_road_accident.png", 2000);

    e.reconstructAt(1);
    c.select(QStringLiteral("B-04"));
    setCamera(window, -35, -40, 700, -330, -40);
    shot("06_historical_reconstruction.png", 2400);

    e.returnToLatest();
    c.select(QStringLiteral("V-F1"));
    setCamera(window, -18, -50, 1500, 0, 30);
    shot("07_latest_state.png", 2000);

    const auto saved = dr::ScenarioRepository::save(QDir(folder).filePath(QStringLiteral("demo_scenario.json")),
                                                    dr::ScenarioRepository::toDocument(e));
    return saved.ok ? 0 : 2;
}

} // namespace

int main(int argc, char* argv[])
{
    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("DEAD RECKONING"));
    QGuiApplication::setOrganizationName(QStringLiteral("NUST IGIS CS-212"));
    QSurfaceFormat::setDefaultFormat(QQuick3D::idealSurfaceFormat(4));
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    dr::ui::SimulationController controller;
    QQmlApplicationEngine engine;
    engine.setInitialProperties({{QStringLiteral("controller"), QVariant::fromValue(&controller)}});
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.loadFromModule("DeadReckoning", "Main");
    if (engine.rootObjects().isEmpty())
        return 1;

    const QStringList args = QGuiApplication::arguments();
    const int captureAt = int(args.indexOf(QStringLiteral("--capture")));
    if (captureAt >= 0 && captureAt + 1 < args.size()) {
        auto* window = qobject_cast<QQuickWindow*>(engine.rootObjects().first());
        return window ? runCapture(window, controller, args.at(captureAt + 1)) : 3;
    }
    return app.exec();
}
