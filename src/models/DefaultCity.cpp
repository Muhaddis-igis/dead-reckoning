// The predefined scenario city (fixed coordinates, no external data).
// Three avenues x four streets form six blocks; buildings sit on the blocks.

#include "models/Building.h"
#include "models/City.h"
#include "models/EmergencyVehicle.h"
#include "models/Road.h"
#include "models/UtilityFacility.h"

namespace dr {

namespace {

constexpr double kAvenueY[] = {120.0, 440.0, 760.0};
constexpr double kStreetX[] = {80.0, 460.0, 860.0, 1260.0};
const char* const kAvenueNames[] = {"North Avenue", "Central Avenue", "South Avenue"};
const char* const kStreetNames[] = {"Canal Road", "Mall Road", "Ridge Road", "Harbor Road"};
const char* const kAvenueParts[] = {"West", "Middle", "East"};

void addRoads(City& city)
{
    int n = 1;
    auto nextId = [&n] { return QStringLiteral("R-%1").arg(n++, 2, 10, QLatin1Char('0')); };

    for (int a = 0; a < 3; ++a) {
        const int lanes = (a == 1) ? 3 : 2; // Central Avenue is the wide one
        for (int s = 0; s < 3; ++s) {
            city.addEntity(std::make_unique<Road>(
                nextId(),
                QStringLiteral("%1 (%2)").arg(QLatin1String(kAvenueNames[a]), QLatin1String(kAvenueParts[s])),
                Point2D(kStreetX[s], kAvenueY[a]), Point2D(kStreetX[s + 1], kAvenueY[a]), lanes));
        }
    }
    for (int s = 0; s < 4; ++s) {
        for (int a = 0; a < 2; ++a) {
            city.addEntity(std::make_unique<Road>(
                nextId(),
                QStringLiteral("%1 (%2)").arg(QLatin1String(kStreetNames[s]),
                                              a == 0 ? QStringLiteral("North") : QStringLiteral("South")),
                Point2D(kStreetX[s], kAvenueY[a]), Point2D(kStreetX[s], kAvenueY[a + 1]), 2));
        }
    }
}

void addBuilding(City& city, const char* id, const char* name, BuildingType type, Rect2D r, int floors)
{
    city.addEntity(std::make_unique<Building>(QLatin1String(id), QLatin1String(name), type, r, floors));
}

void addUtility(City& city, const char* id, const char* name, ServiceType s, Rect2D r)
{
    city.addEntity(std::make_unique<UtilityFacility>(QLatin1String(id), QLatin1String(name), s, r, 260));
}

} // namespace

City City::createDefault()
{
    City city(QStringLiteral("Dead Reckoning - Sector 7"));
    addRoads(city);

    using BT = BuildingType;
    // North-west block
    addBuilding(city, "B-01", "Station 1 Fire House", BT::FireStation, {112, 152, 150, 92}, 2);
    addBuilding(city, "B-02", "Maple Residences", BT::Residential, {284, 152, 144, 112}, 6);
    addBuilding(city, "B-03", "Cedar Flats", BT::Residential, {112, 290, 128, 118}, 4);
    addBuilding(city, "B-04", "Northgate Market", BT::Commercial, {262, 296, 166, 112}, 2);
    // North-middle block
    addBuilding(city, "B-05", "City General Hospital", BT::Hospital, {492, 152, 206, 130}, 8);
    addBuilding(city, "B-06", "Civic Tower", BT::Office, {720, 152, 108, 130}, 14);
    addBuilding(city, "B-07", "Lakeview Homes", BT::Residential, {492, 318, 146, 90}, 3);
    addUtility(city, "U-03", "Telecom Exchange", ServiceType::Telecom, {660, 318, 168, 90});
    // North-east block
    addUtility(city, "U-01", "North Power Substation", ServiceType::Power, {892, 152, 156, 112});
    addBuilding(city, "B-08", "Harbor Offices", BT::Office, {1070, 152, 158, 112}, 9);
    addBuilding(city, "B-09", "Eastside Mall", BT::Commercial, {892, 290, 336, 118}, 3);
    // South-west block
    addBuilding(city, "B-10", "Oak Terrace", BT::Residential, {112, 472, 144, 112}, 5);
    addBuilding(city, "B-11", "Bazaar Plaza", BT::Commercial, {278, 472, 150, 112}, 2);
    addBuilding(city, "B-12", "Pine Court", BT::Residential, {112, 612, 316, 116}, 7);
    // South-middle block
    addUtility(city, "U-02", "Water Pumping Station", ServiceType::Water, {492, 472, 156, 112});
    addBuilding(city, "B-13", "Central Arcade", BT::Commercial, {670, 472, 158, 112}, 3);
    addBuilding(city, "B-14", "Municipal Works Depot", BT::Office, {492, 624, 336, 104}, 2);
    // South-east block
    addBuilding(city, "B-15", "Riverside Apartments", BT::Residential, {892, 472, 156, 256}, 10);
    addBuilding(city, "B-16", "Tech Park", BT::Office, {1070, 472, 158, 112}, 6);
    addBuilding(city, "B-17", "Southgate Shops", BT::Commercial, {1070, 612, 158, 116}, 2);

    // Emergency units parked at their bases.
    city.addEntity(std::make_unique<FireTruck>(QStringLiteral("V-F1"), QStringLiteral("Engine 1"),
                                               Point2D(150, 268), QStringLiteral("B-01")));
    city.addEntity(std::make_unique<FireTruck>(QStringLiteral("V-F2"), QStringLiteral("Engine 2"),
                                               Point2D(210, 268), QStringLiteral("B-01")));
    city.addEntity(std::make_unique<Ambulance>(QStringLiteral("V-A1"), QStringLiteral("Medic 1"),
                                               Point2D(530, 300), QStringLiteral("B-05")));
    city.addEntity(std::make_unique<Ambulance>(QStringLiteral("V-A2"), QStringLiteral("Medic 2"),
                                               Point2D(590, 300), QStringLiteral("B-05")));
    city.addEntity(std::make_unique<RepairCrew>(QStringLiteral("V-R1"), QStringLiteral("Utility Crew 1"),
                                                Point2D(560, 604), QStringLiteral("B-14")));
    city.addEntity(std::make_unique<RepairCrew>(QStringLiteral("V-R2"), QStringLiteral("Utility Crew 2"),
                                                Point2D(620, 604), QStringLiteral("B-14")));
    return city;
}

} // namespace dr
