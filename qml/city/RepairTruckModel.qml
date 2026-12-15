import QtQuick
import QtQuick3D

// Utility repair truck: orange cab, flatbed with a small crane. Faces +x.
Node {
    id: v
    property bool lightsOn: false
    property real flash: 0

    component Part: Model {
        id: part
        property color color: "#f2a23a"
        property real sx: 10
        property real sy: 10
        property real sz: 10
        property real glow: 0
        source: "#Cube"
        pickable: true
        scale: Qt.vector3d(sx / 100, sy / 100, sz / 100)
        materials: PrincipledMaterial {
            baseColor: part.color
            roughness: 0.5
            emissiveFactor: Qt.vector3d(part.glow * part.color.r, part.glow * part.color.g, part.glow * part.color.b)
        }
    }
    component Wheel: Model {
        source: "#Cylinder"
        pickable: true
        y: 2.4
        eulerRotation.x: 90
        scale: Qt.vector3d(0.048, 0.024, 0.048)
        materials: PrincipledMaterial { baseColor: "#15181d"; roughness: 0.9 }
    }

    Part { x: 9; y: 6.4; sx: 8; sy: 8.4; sz: 10.6 }                         // cab
    Part { x: 12.9; y: 7.6; sx: 0.4; sy: 3.2; sz: 8.8; color: "#1b2533" }   // windscreen
    Part { x: -5; y: 4.4; sx: 20; sy: 2.6; sz: 11; color: "#4a5361" }      // flatbed
    Part { x: -9; y: 7.4; sx: 8; sy: 4; sz: 9; color: "#6f7782" }          // equipment box
    // crane boom
    Part { x: -1; y: 8.5; sx: 2.4; sy: 6; sz: 2.4; color: "#f2c230" }
    Part { x: -6; y: 12; sx: 12; sy: 1.6; sz: 1.6; color: "#f2c230"; eulerRotation.z: 18 }
    // beacon
    Part { x: 9; y: 11.2; sx: 2.2; sy: 1.4; sz: 2.2; color: "#ffb020"; glow: v.lightsOn ? 3.2 * v.flash : 0.25 }
    Part { x: 13.1; y: 4.8; z: 3.6; sx: 0.4; sy: 1.4; sz: 2; color: "#fff4d6"; glow: 1.2 }
    Part { x: 13.1; y: 4.8; z: -3.6; sx: 0.4; sy: 1.4; sz: 2; color: "#fff4d6"; glow: 1.2 }

    Wheel { x: 8; z: 5.3 }
    Wheel { x: 8; z: -5.3 }
    Wheel { x: -8; z: 5.3 }
    Wheel { x: -8; z: -5.3 }
}
