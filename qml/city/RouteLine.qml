import QtQuick
import QtQuick3D
import DeadReckoning

// Glowing route of a moving unit, drawn on the road surface segment by
// segment from the route stored in the C++ Vehicle.
Node {
    id: line

    property var route: []       // [{x, z}, ...] in scene coordinates
    property bool returning: false

    readonly property color tone: returning ? Theme.steel : Theme.cyan

    Repeater3D {
        model: Math.max(0, line.route.length - 1)
        delegate: Node {
            required property int index
            readonly property var a: line.route[index]
            readonly property var b: line.route[index + 1]
            readonly property real dx: b.x - a.x
            readonly property real dz: b.z - a.z
            readonly property real len: Math.sqrt(dx * dx + dz * dz)

            x: (a.x + b.x) / 2
            z: (a.z + b.z) / 2
            y: 1.8
            eulerRotation.y: -Math.atan2(dz, dx) * 180 / Math.PI

            Model {
                source: "#Cube"
                scale: Qt.vector3d((parent.len + 3) / 100, 0.006, 0.03)
                materials: PrincipledMaterial {
                    baseColor: line.tone
                    emissiveFactor: line.returning ? Qt.vector3d(0.2, 0.3, 0.4) : Qt.vector3d(0.15, 1.6, 2.0)
                    lighting: PrincipledMaterial.NoLighting
                }
            }
        }
    }
    // Destination puck
    Model {
        visible: line.route.length > 1
        source: "#Cylinder"
        x: line.route.length ? line.route[line.route.length - 1].x : 0
        z: line.route.length ? line.route[line.route.length - 1].z : 0
        y: 2
        scale: Qt.vector3d(0.09, 0.01, 0.09)
        materials: PrincipledMaterial {
            baseColor: line.tone
            emissiveFactor: Qt.vector3d(0.2, 1.8, 2.2)
            lighting: PrincipledMaterial.NoLighting
        }
    }
}
