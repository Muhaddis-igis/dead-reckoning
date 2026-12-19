#include "rendering/RoadGeometry.h"

#include "rendering/MeshBuilder.h"

#include <cmath>

namespace dr::ui {

namespace {
constexpr float kTile = 64.0f;      // world units per texture repeat along the road
constexpr float kSurface = 1.0f;    // top of the asphalt
constexpr float kJointLift = 0.02f; // joint patches sit just above the ribbon
constexpr int kJointSides = 18;
const QVector2D kPlainAsphalt(0.75f, 0.3f); // texel without lane markings
} // namespace

RoadGeometry::RoadGeometry(QQuick3DObject* parent) : QQuick3DGeometry(parent) {}

void RoadGeometry::setPath(const QVariantList& p)
{
    if (p == m_path)
        return;
    m_path = p;
    rebuild();
    emit pathChanged();
}

void RoadGeometry::setRoadWidth(float w)
{
    if (qFuzzyCompare(w, m_width))
        return;
    m_width = w;
    rebuild();
    emit roadWidthChanged();
}

void RoadGeometry::setJoints(bool j)
{
    if (j == m_joints)
        return;
    m_joints = j;
    rebuild();
    emit jointsChanged();
}

void RoadGeometry::rebuild()
{
    std::vector<QVector2D> pts;
    for (int i = 0; i + 1 < m_path.size(); i += 2)
        pts.emplace_back(m_path.at(i).toFloat(), m_path.at(i + 1).toFloat());

    MeshBuilder mesh;
    mesh.beginSubset();
    const QVector3D up(0.0f, 1.0f, 0.0f);
    const float half = m_width / 2.0f;
    float u = 0.0f;
    for (std::size_t i = 1; i < pts.size(); ++i) {
        const QVector2D a = pts[i - 1], b = pts[i];
        const QVector2D d = b - a;
        const float len = d.length();
        if (len < 1e-3f)
            continue;
        const QVector2D n(-d.y() / len * half, d.x() / len * half);
        const float u1 = u + len / kTile;
        const quint32 v0 = mesh.vertex({a.x() + n.x(), kSurface, a.y() + n.y()}, up, {u, 0.0f});
        const quint32 v1 = mesh.vertex({b.x() + n.x(), kSurface, b.y() + n.y()}, up, {u1, 0.0f});
        const quint32 v2 = mesh.vertex({b.x() - n.x(), kSurface, b.y() - n.y()}, up, {u1, 1.0f});
        const quint32 v3 = mesh.vertex({a.x() - n.x(), kSurface, a.y() - n.y()}, up, {u, 1.0f});
        mesh.triangle(v0, v1, v2);
        mesh.triangle(v0, v2, v3);
        u = u1;
    }
    if (m_joints) {
        const float r = half * 1.12f;
        for (const QVector2D& c : pts) {
            const quint32 centre = mesh.vertex({c.x(), kSurface + kJointLift, c.y()}, up, kPlainAsphalt);
            quint32 first = 0, prev = 0;
            for (int k = 0; k <= kJointSides; ++k) {
                const float t = float(k) / kJointSides * 6.2831853f;
                const quint32 v = k == kJointSides ? first
                    : mesh.vertex({c.x() + r * std::cos(t), kSurface + kJointLift, c.y() + r * std::sin(t)}, up, kPlainAsphalt);
                if (k == 0)
                    first = v;
                else
                    mesh.triangle(centre, prev, v);
                prev = v;
            }
        }
    }
    mesh.apply(*this);
}

} // namespace dr::ui
