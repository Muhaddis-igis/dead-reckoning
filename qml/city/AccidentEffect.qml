import QtQuick
import QtQuick3D
import DeadReckoning

// Road accident scene: two crashed cars across the lanes, debris, a
// flashing hazard light and a glowing marker disc on the asphalt.
Node {
    id: fx

    property bool active: false
    property real roadWidth: 26

    property real flash: 0
    SequentialAnimation on flash {
        running: fx.active
        loops: Animation.Infinite
        NumberAnimation { to: 1; duration: 90 }
        PauseAnimation { duration: 260 }
        NumberAnimation { to: 0; duration: 90 }
        PauseAnimation { duration: 260 }
    }

    component Car: Node {
        id: car
        property color paint: "#3b6fb5"
        Model {
            source: "#Cube"; pickable: true
            y: 3.2; scale: Qt.vector3d(0.17, 0.045, 0.08)
            materials: PrincipledMaterial { baseColor: car.paint; metalness: 0.4; roughness: 0.35 }
        }
        Model {
            source: "#Cube"; pickable: true
            y: 7; x: -1; scale: Qt.vector3d(0.09, 0.04, 0.072)
            materials: PrincipledMaterial { baseColor: "#1b2533"; metalness: 0.2; roughness: 0.2 }
        }
    }

    Car { x: -6; z: -3; eulerRotation.y: 28; paint: "#c8ccd2" }
    Car { x: 9; z: 4; eulerRotation.y: -62; paint: "#3b6fb5" }

    // Debris
    Repeater3D {
        model: 6
        delegate: Model {
            required property int index
            source: "#Cube"
            x: -14 + index * 6
            z: ((index * 37) % 11) - 5
            y: 1.2
            eulerRotation.y: index * 47
            scale: Qt.vector3d(0.02, 0.008, 0.012)
            materials: PrincipledMaterial { baseColor: "#9aa3ad" }
        }
    }

    // Marker disc and hazard light
    Model {
        source: "#Cylinder"
        y: 1.3
        scale: Qt.vector3d(fx.roadWidth / 70, 0.004, fx.roadWidth / 70)
        materials: PrincipledMaterial {
            baseColor: Qt.rgba(0.94, 0.47, 0.2, 0.25 + 0.25 * fx.flash)
            emissiveFactor: Qt.vector3d(0.8, 0.3, 0.05)
            alphaMode: PrincipledMaterial.Blend
            lighting: PrincipledMaterial.NoLighting
            depthDrawMode: Material.NeverDepthDraw
        }
    }
    PointLight {
        y: 14
        color: "#ff9a40"
        brightness: fx.active ? 0.3 + 1.5 * fx.flash : 0
        linearFade: 0.01
        quadraticFade: 0.0004
    }
}
