import QtQuick
import QtQuick3D
import DeadReckoning

// Cyan highlight for the selected entity: a translucent volume, a bright
// ground frame and a slowly pulsing glow.
Node {
    id: m

    property real sizeX: 100
    property real sizeZ: 100
    property real height: 40
    property real pad: 8

    property real pulse: 0
    SequentialAnimation on pulse {
        running: m.visible
        loops: Animation.Infinite
        NumberAnimation { to: 1; duration: 700; easing.type: Easing.InOutSine }
        NumberAnimation { to: 0; duration: 700; easing.type: Easing.InOutSine }
    }

    Model {
        source: "#Cube"
        y: m.height / 2
        scale: Qt.vector3d((m.sizeX + m.pad) / 100, (m.height + 2) / 100, (m.sizeZ + m.pad) / 100)
        materials: PrincipledMaterial {
            baseColor: Qt.rgba(0.125, 0.72, 0.835, 0.10 + 0.08 * m.pulse)
            emissiveFactor: Qt.vector3d(0.05, 0.35, 0.45)
            alphaMode: PrincipledMaterial.Blend
            lighting: PrincipledMaterial.NoLighting
            depthDrawMode: Material.NeverDepthDraw
            cullMode: Material.NoCulling
        }
    }

    // Ground frame: four thin glowing bars.
    component Bar: Model {
        source: "#Cube"
        y: 2.6
        materials: PrincipledMaterial {
            baseColor: Theme.cyan
            emissiveFactor: Qt.vector3d(0.3 + 0.9 * m.pulse, 1.6 + 1.2 * m.pulse, 2.0 + 1.2 * m.pulse)
            lighting: PrincipledMaterial.NoLighting
        }
    }
    Bar { z: (m.sizeZ + m.pad) / 2; scale: Qt.vector3d((m.sizeX + m.pad) / 100, 0.012, 0.025) }
    Bar { z: -(m.sizeZ + m.pad) / 2; scale: Qt.vector3d((m.sizeX + m.pad) / 100, 0.012, 0.025) }
    Bar { x: (m.sizeX + m.pad) / 2; scale: Qt.vector3d(0.025, 0.012, (m.sizeZ + m.pad) / 100) }
    Bar { x: -(m.sizeX + m.pad) / 2; scale: Qt.vector3d(0.025, 0.012, (m.sizeZ + m.pad) / 100) }
}
