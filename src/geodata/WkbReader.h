#pragma once
// Decoder for the geometry column of a GeoPackage: the "GP" header defined
// by the GeoPackage standard followed by Well-Known Binary (WKB, ISO or
// extended) geometry. Only the parts the simulation needs are kept: line
// strings (roads) and polygon rings (buildings), in source coordinates.

#include "models/Shapes.h"

#include <QByteArray>
#include <QtEndian>
#include <cstring>
#include <vector>

namespace dr {

struct GeometryParts {
    std::vector<Polyline> lines;             // LineString / MultiLineString parts
    std::vector<std::vector<Ring>> polygons; // each polygon: outer ring, then holes

    bool empty() const { return lines.empty() && polygons.empty(); }
};

class WkbReader {
public:
    explicit WkbReader(const QByteArray& data, int offset = 0) : m_data(data), m_pos(offset) {}

    // Parses one complete GeoPackage geometry blob. Throws GeoDataError.
    // [CS-212: File handling] binary format: header, byte order, geometry
    static GeometryParts parseGeoPackage(const QByteArray& blob);

    // Parses a WKB geometry at the current position and appends its parts.
    void readGeometry(GeometryParts& out, int depth = 0);

    int position() const { return m_pos; }

private:
    // [CS-212: Templates and container classes] function template reads any numeric type
    // Reads one value of type T in the current byte order (template).
    template <typename T>
    T read()
    {
        need(int(sizeof(T)));
        T v;
        std::memcpy(&v, m_data.constData() + m_pos, sizeof(T));
        m_pos += int(sizeof(T));
        return m_littleEndian ? qFromLittleEndian(v) : qFromBigEndian(v);
    }
    void need(int bytes) const;
    Point2D readPoint(int dims);
    std::vector<Point2D> readPoints(int dims);

    const QByteArray& m_data;
    int m_pos;
    bool m_littleEndian = true;
};

} // namespace dr
