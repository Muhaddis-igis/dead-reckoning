#include "rendering/FootprintGeometry.h"

#include "rendering/MeshBuilder.h"

#include <cmath>

namespace dr::ui {

namespace {
constexpr float kFloorTile = 44.0f; // wall height covered by one texture tile (as on the cube buildings)
constexpr float kRoofTile = 60.0f;
} // namespace

FootprintGeometry::FootprintGeometry(QQuick3DObject* parent) : QQuick3DGeometry(parent) {}

void FootprintGeometry::setOutline(const QVariantList& o)
{
    if (o == m_outline)
        return;
    m_outline = o;
    rebuild();
    emit outlineChanged();
}

void FootprintGeometry::setHeight(float h)
{
    if (qFuzzyCompare(h, m_height))
        return;
    m_height = h;
    rebuild();
    emit heightChanged();
}

void FootprintGeometry::setWallTile(float t)
{
    if (qFuzzyCompare(t, m_wallTile) || t <= 0.0f)
        return;
    m_wallTile = t;
    rebuild();
    emit wallTileChanged();
}

void FootprintGeometry::rebuild()
{
    std::vector<QVector2D> pts;
    for (int i = 0; i + 1 < m_outline.size(); i += 2)
        pts.emplace_back(m_outline.at(i).toFloat(), m_outline.at(i + 1).toFloat());

    MeshBuilder mesh;
    if (pts.size() >= 3 && m_height > 0.0f) {
        double area2 = 0.0;
        for (std::size_t i = 0; i < pts.size(); ++i) {
            const QVector2D& p = pts[i];
            const QVector2D& q = pts[(i + 1) % pts.size()];
            area2 += double(p.x()) * q.y() - double(q.x()) * p.y();
        }
        const float side = area2 > 0 ? 1.0f : -1.0f; // which side of an edge is outside

        // Walls: one quad per edge, own vertices so every wall has a flat normal.
        mesh.beginSubset();
        float u = 0.0f;
        const float vTop = m_height / kFloorTile;
        for (std::size_t i = 0; i < pts.size(); ++i) {
            const QVector2D a = pts[i];
            const QVector2D b = pts[(i + 1) % pts.size()];
            const QVector2D d = b - a;
            const float len = d.length();
            if (len < 1e-3f)
                continue;
            const QVector3D n(side * d.y() / len, 0.0f, -side * d.x() / len);
            const float u1 = u + len / m_wallTile;
            const quint32 v0 = mesh.vertex({a.x(), 0.0f, a.y()}, n, {u, 0.0f});
            const quint32 v1 = mesh.vertex({b.x(), 0.0f, b.y()}, n, {u1, 0.0f});
            const quint32 v2 = mesh.vertex({b.x(), m_height, b.y()}, n, {u1, vTop});
            const quint32 v3 = mesh.vertex({a.x(), m_height, a.y()}, n, {u, vTop});
            mesh.triangle(v0, v1, v2);
            mesh.triangle(v0, v2, v3);
            u = u1;
        }

        // Roof: triangulated footprint at the top.
        mesh.beginSubset();
        const QVector3D up(0.0f, 1.0f, 0.0f);
        std::vector<quint32> roof;
        for (const QVector2D& p : pts)
            roof.push_back(mesh.vertex({p.x(), m_height, p.y()}, up, {p.x() / kRoofTile, p.y() / kRoofTile}));
        const std::vector<int> tris = triangulate(pts);
        for (std::size_t i = 0; i + 2 < tris.size(); i += 3)
            mesh.triangle(roof[std::size_t(tris[i])], roof[std::size_t(tris[i + 1])], roof[std::size_t(tris[i + 2])]);
    }
    mesh.apply(*this);
}

} // namespace dr::ui
