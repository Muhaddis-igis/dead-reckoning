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

#include "geodata/GeoPackage.h"
#include "geodata/MapImporter.h"
#include "geodata/WkbReader.h"
#include "models/LocalFrame.h"
#include "models/Shapes.h"

#include <QCoreApplication>
#include <QDataStream>
#include <QDir>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <cmath>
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

// --- map data -------------------------------------------------------------------

static QByteArray wkbPoints(QDataStream& s, const std::vector<Point2D>& pts)
{
    s << quint32(pts.size());
    for (const Point2D& p : pts)
        s << p.x() << p.y();
    return {};
}

static QByteArray wkbLine(const std::vector<Point2D>& pts, bool bigEndian = false)
{
    QByteArray out;
    QDataStream s(&out, QIODevice::WriteOnly);
    s.setByteOrder(bigEndian ? QDataStream::BigEndian : QDataStream::LittleEndian);
    s.setFloatingPointPrecision(QDataStream::DoublePrecision);
    s << quint8(bigEndian ? 0 : 1) << quint32(2);
    wkbPoints(s, pts);
    return out;
}

static QByteArray wkbPolygon(const Ring& ring)
{
    QByteArray out;
    QDataStream s(&out, QIODevice::WriteOnly);
    s.setByteOrder(QDataStream::LittleEndian);
    s.setFloatingPointPrecision(QDataStream::DoublePrecision);
    Ring closed = ring;
    closed.push_back(ring.front());
    s << quint8(1) << quint32(3) << quint32(1);
    wkbPoints(s, closed);
    return out;
}

// GeoPackage binary header: magic, version, flags (little endian, no envelope), srs id.
static QByteArray gpkgBlob(const QByteArray& wkb, qint32 srs)
{
    QByteArray out("GP");
    out.append(char(0)).append(char(0x01));
    out.append(reinterpret_cast<const char*>(&srs), 4); // test machines are little endian
    return out + wkb;
}

static Ring square(double e, double n, double size)
{
    return {Point2D(e, n), Point2D(e + size, n), Point2D(e + size, n + size), Point2D(e, n + size)};
}

static void testShapesAndFrames()
{
    std::puts("shapes and local frames");
    const Ring l = {Point2D(0, 0), Point2D(100, 0), Point2D(100, 20), Point2D(20, 20), Point2D(20, 100), Point2D(0, 100)};
    CHECK(std::abs(area(l) - 3600.0) < 1e-9);
    CHECK(pointInPolygon(Point2D(10, 50), l));
    CHECK(!pointInPolygon(Point2D(60, 60), l)); // inside the bounding box, outside the L
    CHECK(pointInPolygon(interiorPoint(l), l));
    CHECK(simplify({Point2D(0, 0), Point2D(50, 0.1), Point2D(100, 0)}, 0.5).size() == 2);

    const Road bent(QStringLiteral("R-X"), QStringLiteral("Bent"), Polyline{Point2D(0, 0), Point2D(100, 0), Point2D(100, 100)});
    CHECK(bent.length() == 200.0);
    CHECK(bent.position() == Point2D(100, 0)); // half way along the road
    CHECK(bent.contains(Point2D(100, 60)) && !bent.contains(Point2D(50, 50)));

    // 0.001 degree of latitude is about 110.9 m at 33.6 N; world y grows southwards.
    const LocalFrame geo(Point2D(72.99, 33.64), true, 1.0, QStringLiteral("WGS 84"), Point2D(700, 430));
    const Point2D north = geo.toWorld(Point2D(72.99, 33.641));
    CHECK(std::abs((430 - north.y()) / LocalFrame::UnitsPerMetre - 110.9) < 0.3);
    CHECK(distance(geo.toSource(north), Point2D(72.99, 33.641)) < 1e-9);
    const LocalFrame utm(Point2D(300000, 3700000), false, 1.0, QStringLiteral("UTM 43N"), Point2D(700, 430));
    CHECK(utm.toWorld(Point2D(300010, 3700000)) == Point2D(720, 430));

    // WKB in both byte orders, wrapped in a GeoPackage header.
    const std::vector<Point2D> pts = {Point2D(1.5, 2.5), Point2D(3.5, -4.25)};
    for (bool be : {false, true}) {
        const GeometryParts g = WkbReader::parseGeoPackage(gpkgBlob(wkbLine(pts, be), 4326));
        CHECK(g.lines.size() == 1 && g.lines.front() == pts);
    }
    CHECK(throws<GeoDataError>([] { WkbReader::parseGeoPackage(QByteArray("GP\0\x01\0\0\0\0\x01\x02", 10)); }));
}

static QString writeTestGeoPackage(const QString& path)
{
    const QString conn = QStringLiteral("test_gpkg_writer");
    {
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), conn);
        db.setDatabaseName(path);
        if (!db.open())
            return db.lastError().text();
        QSqlQuery q(db);
        const char* const ddl[] = {
            "CREATE TABLE gpkg_spatial_ref_sys (srs_name TEXT, srs_id INTEGER PRIMARY KEY, organization TEXT, "
            "organization_coordsys_id INTEGER, definition TEXT, description TEXT)",
            "INSERT INTO gpkg_spatial_ref_sys VALUES ('WGS 84 / UTM zone 43N', 32643, 'EPSG', 32643, "
            "'PROJCS[\"WGS 84 / UTM zone 43N\",GEOGCS[\"WGS 84\",DATUM[\"WGS_1984\"]],UNIT[\"metre\",1]]', '')",
            "CREATE TABLE gpkg_contents (table_name TEXT PRIMARY KEY, data_type TEXT, identifier TEXT, "
            "description TEXT, last_change TEXT, min_x REAL, min_y REAL, max_x REAL, max_y REAL, srs_id INTEGER)",
            "INSERT INTO gpkg_contents (table_name, data_type, srs_id) VALUES ('buildings', 'features', 32643), "
            "('roads', 'features', 32643)",
            "CREATE TABLE gpkg_geometry_columns (table_name TEXT, column_name TEXT, geometry_type_name TEXT, "
            "srs_id INTEGER, z TINYINT, m TINYINT)",
            "INSERT INTO gpkg_geometry_columns VALUES ('buildings', 'geom', 'POLYGON', 32643, 0, 0), "
            "('roads', 'geom', 'LINESTRING', 32643, 0, 0)",
            "CREATE TABLE buildings (fid INTEGER PRIMARY KEY AUTOINCREMENT, geom BLOB, name TEXT, amenity TEXT, "
            "building TEXT, levels INTEGER)",
            "CREATE TABLE roads (fid INTEGER PRIMARY KEY AUTOINCREMENT, geom BLOB, name TEXT, highway TEXT)",
        };
        for (const char* sql : ddl)
            if (!q.exec(QLatin1String(sql)))
                return q.lastError().text();

        const double E = 300000, N = 3700000; // UTM metres
        const auto at = [&](const Ring& r) { Ring o; for (const Point2D& p : r) o.emplace_back(E + p.x(), N + p.y()); return o; };
        struct B { Ring ring; const char* name; const char* amenity; const char* building; int levels; };
        const Ring lShape = {Point2D(300, 120), Point2D(380, 120), Point2D(380, 180), Point2D(350, 180),
                             Point2D(350, 140), Point2D(300, 140)};
        const B buildings[] = {
            {square(20, 20, 30), "Station 9", "fire_station", "yes", 0},
            {square(250, 30, 40), "General Hospital", "hospital", "yes", 0},
            {square(120, 140, 40), "", "", "yes", 5},
            {square(60, 150, 3), "Kiosk", "", "yes", 0},          // 9 m2: too small
            {lShape, "Grid Substation", "", "substation", 0},
            {square(150, 30, 30), "Car park roof", "", "roof", 0}, // excluded by role
        };
        for (const B& b : buildings) {
            q.prepare(QStringLiteral("INSERT INTO buildings (geom, name, amenity, building, levels) VALUES (?, ?, ?, ?, ?)"));
            q.addBindValue(gpkgBlob(wkbPolygon(at(b.ring)), 32643));
            q.addBindValue(QString::fromLatin1(b.name));
            q.addBindValue(*b.amenity ? QVariant(QString::fromLatin1(b.amenity)) : QVariant());
            q.addBindValue(QString::fromLatin1(b.building));
            q.addBindValue(b.levels > 0 ? QVariant(b.levels) : QVariant());
            if (!q.exec())
                return q.lastError().text();
        }
        struct R { std::vector<Point2D> line; const char* name; const char* highway; };
        const R roads[] = {
            {{Point2D(0, 0), Point2D(400, 0)}, "South Street", "residential"},
            {{Point2D(0, 200), Point2D(400, 200)}, "North Street", "residential"},
            {{Point2D(0, 0), Point2D(0, 200)}, "West Lane", "service"},
            {{Point2D(400, 0), Point2D(400, 200)}, "East Lane", "service"},
            {{Point2D(200, 2), Point2D(200, 198)}, "Middle Lane", "service"}, // stops 2 m short at both ends
            {{Point2D(100, 100), Point2D(150, 100)}, "Lost Lane", "service"}, // touches nothing
            {{Point2D(50, 0), Point2D(50, 200)}, "Garden Walk", "footway"},
        };
        for (const R& r : roads) {
            q.prepare(QStringLiteral("INSERT INTO roads (geom, name, highway) VALUES (?, ?, ?)"));
            std::vector<Point2D> pts;
            for (const Point2D& p : r.line)
                pts.emplace_back(E + p.x(), N + p.y());
            q.addBindValue(gpkgBlob(wkbLine(pts), 32643));
            q.addBindValue(QString::fromLatin1(r.name));
            q.addBindValue(QString::fromLatin1(r.highway));
            if (!q.exec())
                return q.lastError().text();
        }
        db.close();
    }
    QSqlDatabase::removeDatabase(conn);
    return {};
}

static void testGeoPackageImport()
{
    std::puts("geopackage import");
    QTemporaryDir dir;
    const QString path = dir.filePath(QStringLiteral("grid.gpkg"));
    const QString error = writeTestGeoPackage(path);
    CHECK(error.isEmpty());
    if (!error.isEmpty())
        std::printf("  %s\n", qPrintable(error));

    MapImportSettings settings;
    {
        const GeoPackage gpkg(path);
        CHECK(gpkg.layers().size() == 2);
        CHECK(gpkg.requireLayer(QStringLiteral("buildings")).isPolygonal());
        CHECK(gpkg.requireLayer(QStringLiteral("roads")).isLinear());
        CHECK(!gpkg.spatialRef(32643).geographic);
        CHECK(gpkg.distinctValues(QStringLiteral("roads"), QStringLiteral("highway")).size() == 3);
        CHECK(throws<GeoDataError>([&] { gpkg.distinctValues(QStringLiteral("roads"), QStringLiteral("x\"; DROP")); }));

        settings = MapImporter::suggest(gpkg);
        CHECK(settings.buildingLayer == QLatin1String("buildings") && settings.roadLayer == QLatin1String("roads"));
        CHECK(settings.typeFields == QStringList({QStringLiteral("amenity"), QStringLiteral("building")}));
        CHECK(settings.roleOf(QStringLiteral("amenity"), QStringLiteral("fire_station")) == MapRole::FireStation);
        CHECK(settings.roleOf(QStringLiteral("building"), QStringLiteral("substation")) == MapRole::PowerUtility);
        CHECK(settings.roleOf(QStringLiteral("building"), QStringLiteral("yes")) == MapRole::Default);
        CHECK(settings.excludedRoadClasses == QStringList{QStringLiteral("footway")});
        CHECK(settings.floorsField == QLatin1String("levels"));
    }
    CHECK(throws<GeoDataError>([&] { GeoPackage bad(dir.filePath(QStringLiteral("missing.gpkg"))); }));

    const ImportResult result = MapImporter::run(settings);
    const ImportReport& rep = result.report;
    const City& city = result.city;
    CHECK(rep.buildingsRead == 6 && rep.buildingsKept == 4);
    CHECK(rep.buildingsTooSmall == 1 && rep.buildingsExcluded == 1);
    CHECK(rep.roadsExcluded == 1);
    CHECK(rep.roadsDisconnected == 1);       // Lost Lane
    CHECK(rep.junctionsAdded == 2);          // both ends of Middle Lane joined
    // South and North Street are cut where Middle Lane joins them: 7 sections.
    CHECK(city.isImported() && city.all<Road>().size() == 7);
    CHECK(RoadNetwork(city).components().size() == 1);
    CHECK(city.all<UtilityFacility>().size() == 1);
    CHECK(city.all<EmergencyVehicle>().size() == 6); // 2 per base; repair crews at a staging point
    CHECK(rep.notes.size() == 2);
    const Building* station = nullptr;
    const Building* homes = nullptr;
    for (const Building* b : city.all<Building>()) {
        if (b->name() == QLatin1String("Station 9"))
            station = b;
        if (b->buildingType() == BuildingType::Residential)
            homes = b;
    }
    CHECK(station && station->buildingType() == BuildingType::FireStation && station->hasOutline());
    CHECK(station && station->sourceInfo().contains(QLatin1String("amenity=fire_station")));
    CHECK(homes && homes->floors() == 5);
    // 30 m square at 2 units per metre.
    CHECK(station && std::abs(area(station->outline()) - 3600.0) < 1.0);
    const auto* truck = city.findAs<EmergencyVehicle>(QStringLiteral("V-F1"));
    CHECK(truck && truck->baseId() == station->id());
    CHECK(city.findAs<EmergencyVehicle>(QStringLiteral("V-R1")) && city.findAs<EmergencyVehicle>(QStringLiteral("V-R1"))->baseId().isEmpty());

    // The imported city saves and loads like the built-in one.
    CHECK(City::fromJson(city.toJson()).toJson() == city.toJson());

    // And it runs: a fire on the residential building, put out by the mapped fire station.
    SimulationEngine engine;
    engine.newScenario(city);
    const QString fire = engine.initiateIncident(EventType::Fire, homes->id(), 2);
    engine.dispatch(QStringLiteral("V-F1"), fire);
    CHECK(engine.currentCity().findAs<Vehicle>(QStringLiteral("V-F1"))->route().size() >= 3);
    engine.advanceClock(60);
    CHECK(engine.currentCity().findAs<Vehicle>(QStringLiteral("V-F1"))->status() == VehicleStatus::AtScene);
    engine.resolve(fire);
    CHECK(conditionOf(engine.currentCity(), qPrintable(homes->id())) == Condition::FireDamaged);
    const QString cut = engine.initiateIncident(EventType::InfrastructureFailure, city.all<UtilityFacility>().front()->id(), 2);
    engine.dispatch(QStringLiteral("V-R1"), cut);
    CHECK(engine.currentCity().incident(cut)->responders().size() == 1);
}

int main(int argc, char** argv)
{
    QCoreApplication app(argc, argv);
    // Each group prints its name, then the number of checks it ran.
    const auto run = [](void (*group)()) {
        const int checks = g_checks, failures = g_failures;
        group();
        std::printf("  %d checks, %d failed\n", g_checks - checks, g_failures - failures);
    };
    run(testValueTypes);
    run(testCityModel);
    run(testIncidentRules);
    run(testResponseAndReconstruction);
    run(testRoadNetwork);
    run(testPersistence);
    run(testShapesAndFrames);
    run(testGeoPackageImport);
    std::printf("\n%d checks, %d failed\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
