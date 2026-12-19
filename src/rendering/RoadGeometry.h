#pragma once
// Flat ribbon mesh along a road's centre line (any number of bends) with a
// round asphalt patch at every vertex, so bends and junctions have no gaps.
// u runs along the road (one tile per `tile` units), v across it, matching
// the lane-marking texture used by the straight built-in roads.

#include <QQuick3DGeometry>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

namespace dr::ui {

class RoadGeometry : public QQuick3DGeometry {
    Q_OBJECT
    QML_ELEMENT
    // Flat list x0, z0, x1, z1, ... in scene coordinates.
    Q_PROPERTY(QVariantList path READ path WRITE setPath NOTIFY pathChanged)
    Q_PROPERTY(float roadWidth READ roadWidth WRITE setRoadWidth NOTIFY roadWidthChanged)
    // false: plain ribbon without joint patches (used for the selection glow)
    Q_PROPERTY(bool joints READ joints WRITE setJoints NOTIFY jointsChanged)

public:
    explicit RoadGeometry(QQuick3DObject* parent = nullptr);

    QVariantList path() const { return m_path; }
    void setPath(const QVariantList& p);
    float roadWidth() const { return m_width; }
    void setRoadWidth(float w);
    bool joints() const { return m_joints; }
    void setJoints(bool j);

signals:
    void pathChanged();
    void roadWidthChanged();
    void jointsChanged();

private:
    void rebuild();

    QVariantList m_path;
    float m_width = 26.0f;
    bool m_joints = true;
};

} // namespace dr::ui
