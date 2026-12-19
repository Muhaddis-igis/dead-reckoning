#pragma once
// Local coordinate system of an imported map.
//
// A reference point inside the mapped area becomes the origin. Source
// coordinates are turned into metres east/north of it, then into world
// units of the simulation (y grows southwards, like the built-in city):
//  - geographic data (longitude/latitude degrees, e.g. EPSG:4326) uses the
//    WGS84 length of one degree at the reference latitude, which is accurate
//    to well under a metre over a few kilometres;
//  - projected data (e.g. UTM) is already in metres (or feet) and is only
//    shifted.
// A default-constructed frame is invalid: the built-in city has no map
// coordinates.

#include "models/Geometry.h"

#include <QJsonObject>
#include <QString>

namespace dr {

class LocalFrame {
public:
    // World units per metre of an imported map. Two units per metre gives
    // buildings, roads and vehicles the same proportions as the built-in city.
    static constexpr double UnitsPerMetre = 2.0;

    LocalFrame() = default;
    LocalFrame(Point2D reference, bool geographic, double metresPerSourceUnit, QString crsName,
               Point2D worldAnchor);

    bool isValid() const { return m_valid; }
    bool isGeographic() const { return m_geographic; }
    Point2D reference() const { return m_reference; } // in source coordinates
    const QString& crsName() const { return m_crsName; }
    double metresPerUnit() const { return m_valid ? 1.0 / UnitsPerMetre : 1.0; }

    Point2D toWorld(const Point2D& source) const;
    Point2D toSource(const Point2D& world) const;
    // Human-readable source position, e.g. "33.64321 N, 72.99012 E".
    QString describe(const Point2D& world) const;
    QString describeReference() const;

    QJsonObject toJson() const;
    static LocalFrame fromJson(const QJsonObject& o);

private:
    void computeScale();

    bool m_valid = false;
    bool m_geographic = false;
    Point2D m_reference;
    double m_metresPerSourceUnit = 1.0;
    QString m_crsName;
    Point2D m_anchor;
    double m_metresPerX = 1.0; // metres per source unit along x (east)
    double m_metresPerY = 1.0; // metres per source unit along y (north)
};

} // namespace dr
