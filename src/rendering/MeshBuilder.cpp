#include "rendering/MeshBuilder.h"

#include <QByteArray>
#include <algorithm>
#include <cstring>

namespace dr::ui {

quint32 MeshBuilder::vertex(const QVector3D& p, const QVector3D& n, const QVector2D& uv)
{
    const float v[8] = {p.x(), p.y(), p.z(), n.x(), n.y(), n.z(), uv.x(), uv.y()};
    m_vertices.insert(m_vertices.end(), v, v + 8);
    m_min = QVector3D(std::min(m_min.x(), p.x()), std::min(m_min.y(), p.y()), std::min(m_min.z(), p.z()));
    m_max = QVector3D(std::max(m_max.x(), p.x()), std::max(m_max.y(), p.y()), std::max(m_max.z(), p.z()));
    return quint32(m_vertices.size() / 8 - 1);
}

void MeshBuilder::triangle(quint32 a, quint32 b, quint32 c)
{
    auto pos = [this](quint32 i) {
        const float* v = &m_vertices[std::size_t(i) * 8];
        return QVector3D(v[0], v[1], v[2]);
    };
    const float* na = &m_vertices[std::size_t(a) * 8 + 3];
    const QVector3D normal(na[0], na[1], na[2]);
    const QVector3D face = QVector3D::crossProduct(pos(b) - pos(a), pos(c) - pos(a));
    if (QVector3D::dotProduct(face, normal) < 0.0f)
        std::swap(b, c); // counter-clockwise when seen from the normal side
    m_indices.insert(m_indices.end(), {a, b, c});
}

void MeshBuilder::apply(QQuick3DGeometry& g) const
{
    g.clear();
    if (m_indices.empty()) {
        g.update();
        return;
    }
    QByteArray vertices(int(m_vertices.size() * sizeof(float)), Qt::Uninitialized);
    std::memcpy(vertices.data(), m_vertices.data(), std::size_t(vertices.size()));
    QByteArray indices(int(m_indices.size() * sizeof(quint32)), Qt::Uninitialized);
    std::memcpy(indices.data(), m_indices.data(), std::size_t(indices.size()));

    g.setStride(8 * sizeof(float));
    g.setPrimitiveType(QQuick3DGeometry::PrimitiveType::Triangles);
    g.addAttribute(QQuick3DGeometry::Attribute::PositionSemantic, 0, QQuick3DGeometry::Attribute::F32Type);
    g.addAttribute(QQuick3DGeometry::Attribute::NormalSemantic, 3 * sizeof(float), QQuick3DGeometry::Attribute::F32Type);
    g.addAttribute(QQuick3DGeometry::Attribute::TexCoord0Semantic, 6 * sizeof(float), QQuick3DGeometry::Attribute::F32Type);
    g.addAttribute(QQuick3DGeometry::Attribute::IndexSemantic, 0, QQuick3DGeometry::Attribute::U32Type);
    g.setVertexData(vertices);
    g.setIndexData(indices);
    g.setBounds(m_min, m_max);
    for (std::size_t i = 0; i < m_subsets.size(); ++i) {
        const quint32 end = i + 1 < m_subsets.size() ? m_subsets[i + 1] : quint32(m_indices.size());
        g.addSubset(m_subsets[i], end - m_subsets[i], m_min, m_max);
    }
    g.update();
}

std::vector<int> triangulate(const std::vector<QVector2D>& poly)
{
    const int n = int(poly.size());
    std::vector<int> out;
    if (n < 3)
        return out;
    double a = 0.0;
    for (int i = 0; i < n; ++i) {
        const QVector2D& p = poly[std::size_t(i)];
        const QVector2D& q = poly[std::size_t((i + 1) % n)];
        a += double(p.x()) * q.y() - double(q.x()) * p.y();
    }
    std::vector<int> idx(static_cast<std::size_t>(n));
    for (int i = 0; i < n; ++i)
        idx[std::size_t(i)] = a > 0 ? i : n - 1 - i; // work counter-clockwise

    auto cross = [](const QVector2D& o, const QVector2D& p, const QVector2D& q) {
        return double(p.x() - o.x()) * (q.y() - o.y()) - double(p.y() - o.y()) * (q.x() - o.x());
    };
    auto inside = [&](const QVector2D& p, const QVector2D& a0, const QVector2D& b0, const QVector2D& c0) {
        return cross(a0, b0, p) >= 0 && cross(b0, c0, p) >= 0 && cross(c0, a0, p) >= 0;
    };

    int guard = 0;
    while (idx.size() > 3 && guard++ < 4 * n * n) {
        bool clipped = false;
        const int m = int(idx.size());
        for (int i = 0; i < m; ++i) {
            const int ia = idx[std::size_t((i + m - 1) % m)], ib = idx[std::size_t(i)], ic = idx[std::size_t((i + 1) % m)];
            const QVector2D &pa = poly[std::size_t(ia)], &pb = poly[std::size_t(ib)], &pc = poly[std::size_t(ic)];
            if (cross(pa, pb, pc) <= 1e-9)
                continue; // reflex or degenerate corner
            bool ear = true;
            for (int j : idx)
                if (j != ia && j != ib && j != ic && inside(poly[std::size_t(j)], pa, pb, pc)) {
                    ear = false;
                    break;
                }
            if (!ear)
                continue;
            out.insert(out.end(), {ia, ib, ic});
            idx.erase(idx.begin() + i);
            clipped = true;
            break;
        }
        if (!clipped)
            break; // self-intersecting outline: fan the rest
    }
    for (std::size_t i = 1; i + 1 < idx.size(); ++i)
        out.insert(out.end(), {idx[0], idx[i], idx[i + 1]});
    return out;
}

} // namespace dr::ui
