#include "geodata/MapImportSettings.h"

namespace dr {

namespace {
struct RoleName {
    MapRole role;
    const char* key;
    const char* display;
    int priority;
};
// Priority: a station or utility tag beats a generic building tag, and any
// real role beats "Exclude" (a fire station drawn as building=shed is kept).
constexpr RoleName kRoles[] = {
    {MapRole::Default, "Default", "Default", 0},
    {MapRole::Exclude, "Exclude", "Skip (do not import)", 1},
    {MapRole::Residential, "Residential", "Residential", 2},
    {MapRole::Commercial, "Commercial", "Commercial", 3},
    {MapRole::Office, "Office", "Office / institution", 4},
    {MapRole::Depot, "Depot", "Repair depot", 5},
    {MapRole::TelecomUtility, "TelecomUtility", "Telecom utility", 6},
    {MapRole::WaterUtility, "WaterUtility", "Water utility", 7},
    {MapRole::PowerUtility, "PowerUtility", "Power utility", 8},
    {MapRole::Hospital, "Hospital", "Hospital", 9},
    {MapRole::FireStation, "FireStation", "Fire station", 10},
};
} // namespace

QString toString(MapRole role)
{
    for (const RoleName& r : kRoles)
        if (r.role == role)
            return QLatin1String(r.key);
    return QStringLiteral("Default");
}

QString displayName(MapRole role)
{
    for (const RoleName& r : kRoles)
        if (r.role == role)
            return QLatin1String(r.display);
    return QStringLiteral("Default");
}

MapRole mapRoleFromString(const QString& key)
{
    for (const RoleName& r : kRoles)
        if (key == QLatin1String(r.key))
            return r.role;
    return MapRole::Default;
}

int priority(MapRole role)
{
    for (const RoleName& r : kRoles)
        if (r.role == role)
            return r.priority;
    return 0;
}

} // namespace dr
