#pragma once
// Builds a simulation City from a GeoPackage with building polygons and road
// lines.
//
//  1. Reads the chosen layers and attribute fields (GeoPackage, Qt SQL).
//  2. Gives every building a role from its attribute values
//     (e.g. amenity=hospital -> Hospital, power=substation -> Power utility).
//  3. Converts coordinates into a local frame around a reference point
//     (LocalFrame) and cleans the geometry: tiny buildings dropped, road
//     lines simplified, roads cut at the edge of the built-up area, road
//     ends that touch another road joined to it (T-junctions).
//  4. Keeps the connected street network that vehicles can drive on.
//  5. Stations emergency units at the mapped fire stations, hospitals and
//     depots (or at a staging point when the data has none).

#include "geodata/GeoPackage.h"
#include "geodata/MapImportSettings.h"
#include "models/City.h"

#include <QMap>

namespace dr {

struct ImportReport {
    QString file;
    QString crs;
    QString reference;           // reference point in source coordinates
    double widthMetres = 0.0;    // extent of the imported area
    double heightMetres = 0.0;
    double speedFactor = 1.0;

    int buildingsRead = 0;
    int buildingsKept = 0;
    int buildingsExcluded = 0;   // role "Exclude"
    int buildingsTooSmall = 0;   // under 20 m2
    int buildingsInvalid = 0;    // missing or broken geometry
    int buildingsTrimmed = 0;    // over the limit, farthest from the reference

    int roadsRead = 0;
    int roadsKept = 0;
    int roadsExcluded = 0;       // excluded classes (footways, ...)
    int roadsInvalid = 0;
    int roadsOutside = 0;        // entirely outside the built-up area
    int roadsDisconnected = 0;   // not connected to the main street network
    int roadsTrimmed = 0;
    int junctionsAdded = 0;

    QMap<QString, int> roles;    // role display name -> building count
    int units = 0;
    QStringList notes;
};

struct ImportResult {
    City city;
    ImportReport report;
};

class MapImporter {
public:
    // Sensible defaults for a file: layers by geometry type and name, type
    // fields and value roles by common GIS/OpenStreetMap naming.
    static MapImportSettings suggest(const GeoPackage& gpkg, const QString& buildingLayer = QString(),
                                     const QString& roadLayer = QString());
    static QStringList suggestTypeFields(const LayerInfo& layer);
    static MapRole suggestRole(const QString& field, const QString& value);
    static bool isNonDrivable(const QString& roadClass);

    // Runs the import. Throws GeoDataError when the file or the settings are unusable.
    static ImportResult run(const MapImportSettings& settings);
};

} // namespace dr
