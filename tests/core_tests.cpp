// Basic functional checks of the simulation core, run without the GUI.
// Build target: dr_core_tests  (also registered with CTest).

#include "models/Building.h"
#include "models/City.h"
#include "models/EmergencyVehicle.h"
#include "models/Exceptions.h"
#include "models/Road.h"
#include "models/RoadNetwork.h"
#include "simulation/SimulationEngine.h"
#include "models/UtilityFacility.h"
#include "persistence/ScenarioRepository.h"

#include <QCoreApplication>
#include <QDir>
#include <QTemporaryDir>
#include <cstdio>
#include <functional>

using namespace dr;

namespace {
int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what, int line)
{
    ++g_checks;
    if (!ok) {
        ++g_failures;
        std::printf("  FAIL (line %d): %s\n", line, what);
    }
}
#define CHECK(expr) check((expr), #expr, __LINE__)

// Runs fn and reports whether it threw exception type E.
template <typename E>
bool throws(const std::function<void()>& fn)
{
    try {
        fn();
    } catch (const E&) {
        return true;
    } catch (...) {
        return false;
    }
    return false;
}

Condition conditionOf(const City& c, const char* id) { return c[QLatin1String(id)].condition(); }
} // namespace

static void testValueTypes()
{
    std::puts("value types");
    SimTime t(8, 59);
    ++t;
    CHECK(t.toString() == QLatin1String("09:00"));
    CHECK((t + 75).toString() == QLatin1String("10:15"));
    CHECK(SimTime(8, 0) < t);
    CHECK(distance(Point2D(0, 0), Point2D(3, 4)) == 5.0);
    CHECK(Point2D(1, 2) + Point2D(2, 3) == Point2D(3, 5));
}

static void testCityModel()
{
    std::puts("city model");
    const int before = CityEntity::liveCount();
    {
        City city = City::createDefault();
        CHECK(city.all<Building>().size() == 20);       // 17 buildings + 3 utilities
        CHECK(city.all<UtilityFacility>().size() == 3);
        CHECK(city.all<Road>().size() == 17);
        CHECK(city.all<EmergencyVehicle>().size() == 6);
        CHECK(city.find(Point2D(150, 200)) && city.find(Point2D(150, 200))->id() == QLatin1String("B-01"));

        City copy(city); // deep copy: changing the copy must not change the original
        copy.findAs<Building>(QStringLiteral("B-03"))->ignite(2);
        CHECK(conditionOf(copy, "B-03") == Condition::OnFire);
        CHECK(conditionOf(city, "B-03") == Condition::Normal);
        CHECK(throws<InvalidTargetError>([&] { (void)city[QStringLiteral("NOPE")]; }));
    }
    CHECK(CityEntity::liveCount() == before); // every entity was destroyed
}

static void testIncidentRules()
{
    std::puts("incident rules");
    SimulationEngine engine;
    CHECK(engine.initiateIncident(EventType::Fire, QStringLiteral("B-03")) == QLatin1String("INC-001"));
    CHECK(conditionOf(engine.currentCity(), "B-03") == Condition::OnFire);
    CHECK(engine.log().size() == 1);

    // Invalid targets are rejected and leave the history untouched.
    CHECK(throws<InvalidTargetError>([&] { engine.initiateIncident(EventType::Fire, QStringLiteral("R-01")); }));
    CHECK(throws<InvalidTargetError>(
        [&] { engine.initiateIncident(EventType::InfrastructureFailure, QStringLiteral("B-02")); }));
    CHECK(throws<InvalidTargetError>([&] { engine.initiateIncident(EventType::Fire, QStringLiteral("B-03")); }));
    CHECK(engine.log().size() == 1);

    engine.initiateIncident(EventType::Accident, QStringLiteral("R-04"));
    CHECK(engine.currentCity().findAs<Road>(QStringLiteral("R-04"))->isBlocked());
    engine.initiateIncident(EventType::InfrastructureFailure, QStringLiteral("U-01"));
    CHECK(conditionOf(engine.currentCity(), "U-01") == Condition::Failed);
    CHECK(engine.currentCity().openIncidentCount() == 3);
}

static void testResponseAndReconstruction()
{
    std::puts("response and reconstruction");
    SimulationEngine engine;
    const QString fire = engine.initiateIncident(EventType::Fire, QStringLiteral("B-04"), 3);

    // Wrong unit type, then resolving before anyone arrives: both rejected.
    CHECK(throws<InvalidTargetError>([&] { engine.dispatch(QStringLiteral("V-R1"), fire); }));
    CHECK(throws<InvalidOperationError>([&] { engine.resolve(fire); }));

    const auto candidates = engine.candidatesFor(fire);
    CHECK(!candidates.empty() && candidates.front()->roleFor(EventType::Fire) == ResponseRole::Primary);

    engine.dispatch(QStringLiteral("V-F1"), fire);
    const Vehicle* truck = engine.currentCity().findAs<Vehicle>(QStringLiteral("V-F1"));
    CHECK(truck->status() == VehicleStatus::Responding);
    CHECK(truck->route().size() >= 3); // follows the streets, not a straight line
    CHECK(throws<InvalidOperationError>([&] { engine.dispatch(QStringLiteral("V-F1"), fire); }));

    engine.advanceClock(30); // long enough for the truck to arrive
    CHECK(engine.currentCity().findAs<Vehicle>(QStringLiteral("V-F1"))->status() == VehicleStatus::AtScene);
    CHECK(engine.log().event(2).type() == EventType::Arrival);

    engine.resolve(fire);
    CHECK(conditionOf(engine.currentCity(), "B-04") == Condition::FireDamaged);
    CHECK(engine.currentCity().findAs<Vehicle>(QStringLiteral("V-F1"))->status() == VehicleStatus::Returning);
    CHECK(engine.log().size() == 4);

    // Reconstruct after the first event: the building is burning again there.
    engine.reconstructAt(0);
    CHECK(engine.isHistorical());
    CHECK(conditionOf(engine.displayedCity(), "B-04") == Condition::OnFire);
    CHECK(engine.displayedCity().findAs<Vehicle>(QStringLiteral("V-F1"))->isAvailable());
    CHECK(engine.log().size() == 4); // history untouched
    CHECK(throws<InvalidOperationError>(
        [&] { engine.initiateIncident(EventType::Fire, QStringLiteral("B-02")); }));

    engine.reconstructAt(1); // after dispatch: truck en route
    CHECK(engine.displayedCity().findAs<Vehicle>(QStringLiteral("V-F1"))->status() == VehicleStatus::Responding);

    // Replaying the same history twice gives identical state (determinism).
    const QJsonObject replayA = engine.displayedCity().toJson();
    engine.reconstructAt(1);
    CHECK(engine.displayedCity().toJson() == replayA);

    engine.returnToLatest();
    CHECK(!engine.isHistorical());
    CHECK(conditionOf(engine.displayedCity(), "B-04") == Condition::FireDamaged);

    engine.advanceClock(30); // drive back to the station
    CHECK(engine.currentCity().findAs<Vehicle>(QStringLiteral("V-F1"))->isAvailable());
    CHECK(engine.log().event(engine.log().size() - 1).type() == EventType::Return);
}

static void testRoadNetwork()
{
    std::puts("road network");
    City city = City::createDefault();
    const RoadNetwork net(city);
    CHECK(net.intersectionCount() == 12);
    const Route r = net.route(Point2D(150, 268), Point2D(1150, 650));
    bool onRoads = true;
    for (std::size_t i = 1; i < r.size(); ++i) { // every point after the start lies on a road
        bool hit = false;
        for (const Road* road : city.all<Road>())
            hit = hit || distanceToSegment(r[i], road->start(), road->end()) < 1.0;
        onRoads = onRoads && hit;
    }
    CHECK(onRoads);
    CHECK(net.connectedRoads(QStringLiteral("R-05")).size() == 6);

    // Infrastructure failure on a road section closes it.
    SimulationEngine engine;
    engine.initiateIncident(EventType::InfrastructureFailure, QStringLiteral("R-08"));
    CHECK(conditionOf(engine.currentCity(), "R-08") == Condition::Damaged);
    CHECK(engine.currentCity().findAs<Road>(QStringLiteral("R-08"))->isBlocked());
}

static void testPersistence()
{
    std::puts("persistence");
    QTemporaryDir dir;
    CHECK(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("scenario.json"));

    SimulationEngine original;
    const QString acc = original.initiateIncident(EventType::Accident, QStringLiteral("R-05"), 1);
    original.dispatch(QStringLiteral("V-A1"), acc);
    original.advanceClock(5);
    original.initiateIncident(EventType::InfrastructureFailure, QStringLiteral("U-02"));

    const SaveResult saved = ScenarioRepository::saveAsync(path, original).result(); // worker thread
    CHECK(saved.ok);

    SimulationEngine loaded;
    ScenarioRepository::load(path, loaded);
    CHECK(loaded.log().size() == original.log().size());
    CHECK(loaded.clock() == original.clock());
    CHECK(conditionOf(loaded.currentCity(), "U-02") == Condition::Failed);
    CHECK(loaded.currentCity().findAs<Road>(QStringLiteral("R-05"))->isBlocked());
    CHECK(loaded.currentCity().findAs<Vehicle>(QStringLiteral("V-A1"))->status()
          == original.currentCity().findAs<Vehicle>(QStringLiteral("V-A1"))->status());

    // A broken file is rejected and the engine keeps its previous state.
    QFile bad(dir.filePath(QStringLiteral("bad.json")));
    CHECK(bad.open(QIODevice::WriteOnly));
    bad.write("{ not json");
    bad.close();
    CHECK(throws<PersistenceError>([&] { ScenarioRepository::load(bad.fileName(), loaded); }));
    CHECK(loaded.log().size() == original.log().size());
}

int main(int argc, char** argv)
{
    QCoreApplication app(argc, argv);
    testValueTypes();
    testCityModel();
    testIncidentRules();
    testResponseAndReconstruction();
    testRoadNetwork();
    testPersistence();
    std::printf("\n%d checks, %d failed\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
