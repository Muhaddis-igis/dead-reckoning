#pragma once
// Collects vertices (position, normal, uv) and triangles for a custom Qt
// Quick 3D geometry. Triangles are wound so that their front face looks along
// the given normal, whatever order the corners were passed in.

#include <QQuick3DGeometry>
#include <QVector2D>
#include <QVector3D>
#include <vector>

namespace dr::ui {

class MeshBuilder {
public:
    quint32 vertex(const QVector3D& p, const QVector3D& n, const QVector2D& uv);
    void triangle(quint32 a, quint32 b, quint32 c);
    // Marks the start of a new material subset (index offset).
    void beginSubset() { m_subsets.push_back(quint32(m_indices.size())); }
    bool empty() const { return m_indices.empty(); }

    // Uploads the data into the geometry (one subset per beginSubset()).
    void apply(QQuick3DGeometry& g) const;

private:
    std::vector<float> m_vertices; // 8 floats per vertex
    std::vector<quint32> m_indices;
    std::vector<quint32> m_subsets;
    QVector3D m_min{1e30f, 1e30f, 1e30f};
    QVector3D m_max{-1e30f, -1e30f, -1e30f};
};

// Ear-clipping triangulation of a simple polygon given as (x, z) points.
// Returns index triples into the input; falls back to a fan for broken input.
std::vector<int> triangulate(const std::vector<QVector2D>& polygon);

} // namespace dr::ui
