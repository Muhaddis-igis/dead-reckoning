// DEAD RECKONING - application entry point.
//
// Options:
//   --map <file.gpkg>   start on a custom map imported from a GeoPackage
//                       (suggested layers, fields and roles)
//   --role field=value=Role   extra role mapping for --map, repeatable,
//                       e.g. --role "amenity=clinic=Hospital"
//   --capture <folder>  play a short scripted session (fire, dispatch,
//                       accident, failure, resolution, reconstruction), save
//                       window screenshots and a scenario file into <folder>,
//                       then exit. With --map the script runs on that map,
//                       then walks through the import dialog and reloads the
//                       saved scenario and the format-1 demo scenario.
// Used for documentation and as a smoke test.

#include "controllers/MapImportController.h"
#include "controllers/SimulationController.h"
#include "models/Building.h"
#include "models/EmergencyVehicle.h"
#include "models/Road.h"
#include "models/UtilityFacility.h"
#include "persistence/ScenarioRepository.h"

#include <QDir>
#include <QFile>
#include <QUrl>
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

// Camera looking at an entity from a given yaw/pitch/distance.
void lookAt(QQuickWindow* window, dr::ui::SimulationController& c, const QString& id, double yaw, double pitch,
            double dist)
{
    const QVariantMap p = c.scenePositionOf(id);
    setCamera(window, yaw, pitch, dist, p.value(QStringLiteral("x")).toDouble(), p.value(QStringLiteral("z")).toDouble());
}

// Scripted session on an imported map. Targets are chosen from the data:
// the building nearest the reference point, the longest nearby road and a
// utility when the map has one.
int runMapCapture(QQuickWindow* window, dr::ui::SimulationController& c, const QString& folder, const QString& mapFile)
{
    using namespace dr;
    QDir().mkpath(folder);
    auto shot = [&](const char* name, int settleMs = 1800) {
        wait(settleMs);
        window->grabWindow().save(QDir(folder).filePath(QLatin1String(name)));
    };
    SimulationEngine& e = c.engine();
    const City& city = e.currentCity();
    c.setRunning(false);

    // Fire target: an ordinary building of a fair size, about 400 m from the fire trucks.
    const auto* firstTruck = city.findAs<EmergencyVehicle>(QStringLiteral("V-F1"));
    const Point2D trucks = firstTruck ? firstTruck->home() : Point2D(City::WorldWidth / 2, City::WorldHeight / 2);
    QString house;
    double bestScore = 1e18;
    for (const Building* b : city.all<Building>()) {
        if (b->buildingType() == BuildingType::Utility || b->buildingType() == BuildingType::FireStation
            || b->buildingType() == BuildingType::Hospital || (b->hasOutline() && area(b->outline()) < 1600.0))
            continue;
        const double score = std::abs(distance(b->position(), trucks) - 800.0);
        if (score < bestScore) {
            bestScore = score;
            house = b->id();
        }
    }
    // Accident: the longest road section near the fire.
    const Point2D firePos = city[house].position();
    QString road;
    double longest = 0.0;
    for (const Road* r : city.all<Road>())
        if (distance(r->position(), firePos) < 700.0 && r->length() > longest) {
            longest = r->length();
            road = r->id();
        }
    const auto utilities = city.all<UtilityFacility>();

    QMetaObject::invokeMethod(sceneRig(window), "reset");
    c.select(house);
    shot("map_01_overview.png", 3000);

    const QString fire = e.initiateIncident(EventType::Fire, house, 3);
    lookAt(window, c, house, -30, -34, 620);
    shot("map_02_fire.png", 2600);

    e.advanceClock(1);
    QString truck;
    for (const EmergencyVehicle* v : e.candidatesFor(fire))
        if (v->roleFor(EventType::Fire) == ResponseRole::Primary) {
            truck = v->id();
            e.dispatch(truck, fire);
            break;
        }
    for (const EmergencyVehicle* v : e.candidatesFor(fire))
        if (v->className() == QLatin1String("Ambulance")) {
            e.dispatch(v->id(), fire);
            break;
        }
    e.advanceClock(2);
    c.select(truck);
    lookAt(window, c, house, -12, -55, 1300);
    shot("map_03_dispatch.png");

    const QString acc = e.initiateIncident(EventType::Accident, road, 2);
    QString fail;
    if (!utilities.empty())
        fail = e.initiateIncident(EventType::InfrastructureFailure, utilities.front()->id(), 2);
    for (const EmergencyVehicle* v : e.candidatesFor(acc))
        if (v->roleFor(EventType::Accident) == ResponseRole::Primary) {
            e.dispatch(v->id(), acc);
            break;
        }
    if (!fail.isEmpty())
        for (const EmergencyVehicle* v : e.candidatesFor(fail)) {
            e.dispatch(v->id(), fail);
            break;
        }
    e.advanceClock(3);
    c.select(road);
    lookAt(window, c, road, 25, -40, 560);
    shot("map_04_road_accident.png", 2200);

    QMetaObject::invokeMethod(sceneRig(window), "reset");
    c.select(QString());
    shot("map_05_incidents_overview.png", 2400);

    e.reconstructAt(0);
    c.select(house);
    lookAt(window, c, house, -30, -40, 700);
    shot("map_06_reconstruction.png", 2400);
    e.returnToLatest();

    const QString scenarioFile = QDir(folder).filePath(QStringLiteral("map_scenario.json"));
    const auto saved = ScenarioRepository::save(scenarioFile, ScenarioRepository::toDocument(e));
    if (!saved.ok)
        return 2;
    const int eventsSaved = int(e.log().size());

    // The import dialog, driven the way a user would: open the file, step
    // through the pages, import on the worker thread, show the result.
    QObject* dialog = window->findChild<QObject*>(QStringLiteral("importDialog"));
    if (!dialog || !c.mapImport())
        return 4;
    QMetaObject::invokeMethod(dialog, "openFile", Q_ARG(QVariant, QVariant(QUrl::fromLocalFile(mapFile))));
    for (int page = 0; page < 3; ++page) {
        dialog->setProperty("step", page);
        const QByteArray name = "map_07_import_step" + QByteArray::number(page + 1) + ".png";
        shot(name.constData(), 1200);
    }
    bool importDone = false, importOk = false;
    QObject::connect(c.mapImport(), &ui::MapImportController::finished, window,
                     [&](bool ok, const QString&, const QVariantMap&) { importDone = true; importOk = ok; });
    QMetaObject::invokeMethod(dialog, "startImport");
    QElapsedTimer t;
    t.start();
    while (!importDone && t.elapsed() < 60000)
        wait(100);
    if (!importOk)
        return 5;
    shot("map_07_import_step4.png", 1500);
    QMetaObject::invokeMethod(dialog, "close");

    // Save/load round trips: the imported scenario (format 2) and the
    // built-in demo scenario written by version 2 (format 1).
    if (!c.loadScenario(QUrl::fromLocalFile(scenarioFile)) || int(c.engine().log().size()) != eventsSaved)
        return 6;
    const QString legacy = QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("../scenarios/demo_scenario.json"));
    if (QFile::exists(legacy) && !c.loadScenario(QUrl::fromLocalFile(legacy)))
        return 7;
    return 0;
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
    const int mapAt = int(args.indexOf(QStringLiteral("--map")));
    const bool onMap = mapAt >= 0 && mapAt + 1 < args.size();
    if (onMap) {
        QString error;
        QStringList roles;
        for (int i = 0; i + 1 < args.size(); ++i)
            if (args.at(i) == QLatin1String("--role"))
                roles << args.at(i + 1);
        if (!controller.mapImport()->importWithDefaults(args.at(mapAt + 1), roles, &error)) {
            qWarning("Map import failed: %s", qPrintable(error));
            emit controller.errorOccurred(error);
        }
    }
    const int captureAt = int(args.indexOf(QStringLiteral("--capture")));
    if (captureAt >= 0 && captureAt + 1 < args.size()) {
        auto* window = qobject_cast<QQuickWindow*>(engine.rootObjects().first());
        if (!window)
            return 3;
        return onMap ? runMapCapture(window, controller, args.at(captureAt + 1), args.at(mapAt + 1))
                     : runCapture(window, controller, args.at(captureAt + 1));
    }
    return app.exec();
}
