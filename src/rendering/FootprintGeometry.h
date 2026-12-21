#pragma once
// Prism mesh for an imported building: the footprint polygon extruded to
// `height`. Subset 0 is the walls (facade texture, u along the perimeter,
// v up the wall), subset 1 the flat roof (roof texture in plan).

#include <QQuick3DGeometry>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

// [CS-212: Namespaces] nested namespace for QML types
namespace dr::ui {

// [CS-212: Advanced topics] C++ class registered as a QML type that builds a 3D mesh
class FootprintGeometry : public QQuick3DGeometry {
    Q_OBJECT
    QML_ELEMENT
    // Flat list x0, z0, x1, z1, ... relative to the model origin.
    Q_PROPERTY(QVariantList outline READ outline WRITE setOutline NOTIFY outlineChanged)
    Q_PROPERTY(float height READ height WRITE setHeight NOTIFY heightChanged)
    Q_PROPERTY(float wallTile READ wallTile WRITE setWallTile NOTIFY wallTileChanged)

public:
    explicit FootprintGeometry(QQuick3DObject* parent = nullptr);

    QVariantList outline() const { return m_outline; }
    void setOutline(const QVariantList& o);
    float height() const { return m_height; }
    void setHeight(float h);
    float wallTile() const { return m_wallTile; }
    void setWallTile(float t);

signals:
    void outlineChanged();
    void heightChanged();
    void wallTileChanged();

private:
    void rebuild();

    QVariantList m_outline;
    float m_height = 30.0f;
    float m_wallTile = 80.0f;
};

} // namespace dr::ui
