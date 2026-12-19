#pragma once
// What the user chose in the import dialog: which layers hold buildings and
// roads, which attribute fields describe the entity type (e.g. amenity,
// building), and what simulation role each field value gets
// (e.g. amenity=hospital -> Hospital).

#include "models/Geometry.h"

#include <QHash>
#include <QString>
#include <QStringList>

namespace dr {

// Role of an imported building in the simulation.
enum class MapRole {
    Default,        // not mapped: uses MapImportSettings::defaultRole
    Residential,
    Commercial,
    Office,
    Hospital,       // ambulance base
    FireStation,    // fire truck base
    Depot,          // repair crew base
    PowerUtility,   // infrastructure failure targets
    WaterUtility,
    TelecomUtility,
    Exclude,        // not imported (e.g. roofs, carports, ruins)
};

QString toString(MapRole role);         // stable key, e.g. "FireStation"
QString displayName(MapRole role);      // e.g. "Fire station"
MapRole mapRoleFromString(const QString& key); // unknown text -> Default
// When one feature matches several roles, the one with the higher priority wins.
int priority(MapRole role);

struct MapImportSettings {
    QString path;

    // Layers
    QString buildingLayer;
    QString roadLayer;

    // Buildings
    QStringList typeFields;              // fields that hold the entity type
    QHash<QString, MapRole> valueRoles;  // key(field, value) -> role
    MapRole defaultRole = MapRole::Residential;
    QString nameField;
    QString floorsField;                 // number of storeys
    QString heightField;                 // height in metres (used when there is no floors value)

    // Roads
    QString roadNameField;
    QString roadClassField;              // e.g. highway
    QString lanesField;
    QStringList excludedRoadClasses;     // e.g. footway, path, steps

    // Local coordinate system: reference point in source coordinates.
    // Default: centre of the buildings' extent.
    bool customReference = false;
    Point2D reference;

    // Large files are trimmed to the features closest to the reference point.
    int maxBuildings = 4000;
    int maxRoads = 3000;

    static QString key(const QString& field, const QString& value)
    {
        return field + QLatin1Char('=') + value;
    }
    MapRole roleOf(const QString& field, const QString& value) const
    {
        return valueRoles.value(key(field, value), MapRole::Default);
    }
};

} // namespace dr
