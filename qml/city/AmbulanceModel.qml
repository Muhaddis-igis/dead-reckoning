import QtQuick
import QtQuick3D

// Ambulance: white box body with red stripe, red cross on the roof. Faces +x.
Node {
    id: v
    property bool lightsOn: false
    property real flash: 0

    component Part: Model {
        id: part
        property color color: "#f4f6f8"
        property real sx: 10
        property real sy: 10
        property real sz: 10
        property real glow: 0
        source: "#Cube"
        pickable: true
        scale: Qt.vector3d(sx / 100, sy / 100, sz / 100)
        materials: PrincipledMaterial {
            baseColor: part.color
            roughness: 0.45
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

    Part { x: -3; y: 7.6; sx: 18; sy: 10.6; sz: 11 }                       // box body
    Part { x: 9; y: 6; sx: 8; sy: 7.4; sz: 10.4; color: "#e9ecef" }       // cab
    Part { x: 12.9; y: 7.4; sx: 0.4; sy: 3.2; sz: 8.8; color: "#1b2533" } // windscreen
    Part { x: -1; y: 6; sx: 26.2; sy: 1.8; sz: 11.2; color: "#d81e2a" }   // red stripe
    // roof cross
    Part { x: -3; y: 13; sx: 8; sy: 0.4; sz: 2.4; color: "#d81e2a" }
    Part { x: -3; y: 13; sx: 2.4; sy: 0.4; sz: 8; color: "#d81e2a" }
    // light bar
    Part { x: 8.5; y: 10.2; z: 2; sx: 2.6; sy: 1.1; sz: 3.2; color: "#ff2b2b"; glow: v.lightsOn ? 3 * v.flash : 0.2 }
    Part { x: 8.5; y: 10.2; z: -2; sx: 2.6; sy: 1.1; sz: 3.2; color: "#3c7bff"; glow: v.lightsOn ? 3 * (1 - v.flash) : 0.2 }
    Part { x: 13.1; y: 4.6; z: 3.6; sx: 0.4; sy: 1.4; sz: 2; color: "#fff4d6"; glow: 1.2 }
    Part { x: 13.1; y: 4.6; z: -3.6; sx: 0.4; sy: 1.4; sz: 2; color: "#fff4d6"; glow: 1.2 }

    Wheel { x: 8; z: 5.3 }
    Wheel { x: 8; z: -5.3 }
    Wheel { x: -8; z: 5.3 }
    Wheel { x: -8; z: -5.3 }
}
