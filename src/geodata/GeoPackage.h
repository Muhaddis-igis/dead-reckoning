#pragma once
// Read-only access to an OGC GeoPackage file (an SQLite database) through
// Qt SQL and its SQLite driver. Lists the feature layers with their fields
// and coordinate system, reads attribute value statistics for the import
// dialog, and streams features (geometry + chosen attributes).
//
// RAII: the constructor opens a private database connection and the
// destructor closes and removes it. Not copyable. A connection may only be
// used by the thread that created it, so the importer creates its own
// GeoPackage object on the worker thread.

#include "geodata/WkbReader.h"

#include <QList>
#include <QString>
#include <QStringList>
#include <functional>

class QSqlDatabase;

namespace dr {

struct FieldInfo {
    QString name;
    QString type; // SQLite declared type, e.g. TEXT, INTEGER, REAL
};

struct SpatialRef {
    int srsId = 0;
    QString name;
    QString organization;
    int code = 0;
    bool geographic = false;   // degrees of longitude/latitude
    double metresPerUnit = 1.0; // projected systems: length of one unit

    QString label() const; // e.g. "WGS 84 (EPSG:4326)"
};

// [CS-212: Flow control and composite data types] struct describing one map layer
struct LayerInfo {
    QString name;
    QString geometryColumn;
    QString geometryType; // POLYGON, MULTIPOLYGON, LINESTRING, GEOMETRY, ...
    QString keyColumn;    // integer primary key (feature id)
    int srsId = 0;
    qint64 featureCount = 0;
    bool hasExtent = false;  // gpkg_contents min/max columns are optional
    Rect2D extent;           // source coordinates
    QList<FieldInfo> fields; // attribute columns (no geometry, no key)

    bool isPolygonal() const;
    bool isLinear() const;
    bool hasField(const QString& field) const;
};

struct ValueCount {
    QString value;
    qint64 count = 0;
};

struct Feature {
    qint64 fid = 0;
    GeometryParts geometry;
    bool geometryError = false; // blob could not be decoded
    QStringList values; // same order as the requested fields; empty string for NULL
};

class GeoPackage {
public:
    explicit GeoPackage(const QString& path); // throws GeoDataError
    ~GeoPackage();
    // [CS-212: Constructors and destructors] copying is deleted for a resource owner
    GeoPackage(const GeoPackage&) = delete;
    GeoPackage& operator=(const GeoPackage&) = delete;

    const QString& path() const { return m_path; }
    const QList<LayerInfo>& layers() const { return m_layers; }
    const LayerInfo* layer(const QString& name) const;
    const LayerInfo& requireLayer(const QString& name) const; // throws GeoDataError

    SpatialRef spatialRef(int srsId) const;

    // Most frequent non-empty values of a field (for the value -> role table).
    QList<ValueCount> distinctValues(const QString& layer, const QString& field, int limit = 200) const;

    // Calls sink once per feature. Fields must exist in the layer.
    void readFeatures(const QString& layer, const QStringList& fields,
                      const std::function<void(Feature&)>& sink) const;

    static QString quoted(const QString& identifier); // SQL identifier quoting

private:
    QSqlDatabase database() const;
    void loadLayers();

    QString m_path;
    QString m_connection;
    QList<LayerInfo> m_layers;
};

} // namespace dr
