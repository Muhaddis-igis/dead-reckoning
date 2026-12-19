#include "geodata/WkbReader.h"

#include "models/Exceptions.h"

namespace dr {

namespace {
constexpr quint32 kEwkbZ = 0x80000000u;
constexpr quint32 kEwkbM = 0x40000000u;
constexpr quint32 kEwkbSrid = 0x20000000u;
constexpr int kMaxDepth = 8;           // nested collections
constexpr quint32 kMaxCount = 5000000; // sanity limit for counts read from the file
} // namespace

void WkbReader::need(int bytes) const
{
    if (m_pos < 0 || m_pos + bytes > m_data.size())
        throw GeoDataError(QStringLiteral("Geometry data is truncated"));
}

Point2D WkbReader::readPoint(int dims)
{
    const double x = read<double>();
    const double y = read<double>();
    for (int i = 2; i < dims; ++i)
        (void)read<double>(); // Z and/or M are not used
    return {x, y};
}

std::vector<Point2D> WkbReader::readPoints(int dims)
{
    const quint32 n = read<quint32>();
    if (n > kMaxCount)
        throw GeoDataError(QStringLiteral("Geometry has an invalid point count"));
    need(int(n) * dims * 8);
    std::vector<Point2D> pts;
    pts.reserve(n);
    for (quint32 i = 0; i < n; ++i)
        pts.push_back(readPoint(dims));
    return pts;
}

void WkbReader::readGeometry(GeometryParts& out, int depth)
{
    if (depth > kMaxDepth)
        throw GeoDataError(QStringLiteral("Geometry collections are nested too deeply"));
    need(1);
    m_littleEndian = m_data.at(m_pos++) == 1;
    quint32 type = read<quint32>();

    // Extended WKB (PostGIS style) flags, then ISO numbering (1000 = Z, 2000 = M, 3000 = ZM).
    int dims = 2;
    if (type & (kEwkbZ | kEwkbM | kEwkbSrid)) {
        dims += (type & kEwkbZ) ? 1 : 0;
        dims += (type & kEwkbM) ? 1 : 0;
        if (type & kEwkbSrid)
            (void)read<quint32>();
        type &= 0x0fffffffu;
    }
    const quint32 iso = type / 1000;
    type %= 1000;
    if (iso == 1 || iso == 2)
        dims = 3;
    else if (iso == 3)
        dims = 4;

    switch (type) {
    case 1: // Point: not needed for buildings or roads
        (void)readPoint(dims);
        break;
    case 2: // LineString
        out.lines.push_back(readPoints(dims));
        break;
    case 3: { // Polygon
        const quint32 rings = read<quint32>();
        if (rings > kMaxCount)
            throw GeoDataError(QStringLiteral("Polygon has an invalid ring count"));
        std::vector<Ring> polygon;
        for (quint32 i = 0; i < rings; ++i)
            polygon.push_back(readPoints(dims));
        out.polygons.push_back(std::move(polygon));
        break;
    }
    case 4: case 5: case 6: case 7: { // Multi* and GeometryCollection: nested geometries
        const quint32 n = read<quint32>();
        if (n > kMaxCount)
            throw GeoDataError(QStringLiteral("Collection has an invalid part count"));
        for (quint32 i = 0; i < n; ++i)
            readGeometry(out, depth + 1);
        break;
    }
    default:
        throw GeoDataError(QStringLiteral("Unsupported geometry type %1 (curves are not supported)").arg(type));
    }
}

GeometryParts WkbReader::parseGeoPackage(const QByteArray& blob)
{
    GeometryParts parts;
    if (blob.isEmpty())
        return parts;
    int offset = 0;
    if (blob.size() >= 8 && blob.at(0) == 'G' && blob.at(1) == 'P') {
        const auto flags = quint8(blob.at(3));
        if (flags & 0x10) // empty geometry
            return parts;
        static const int envelopeBytes[] = {0, 32, 48, 48, 64};
        const int envelope = (flags >> 1) & 0x07;
        if (envelope > 4)
            throw GeoDataError(QStringLiteral("Invalid GeoPackage geometry header"));
        offset = 8 + envelopeBytes[envelope];
    }
    // Without the "GP" magic the blob is treated as plain WKB.
    WkbReader reader(blob, offset);
    reader.readGeometry(parts);
    return parts;
}

} // namespace dr
