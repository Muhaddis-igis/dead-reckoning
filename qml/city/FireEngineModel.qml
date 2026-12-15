import QtQuick
import QtQuick3D

// Fire engine: red body, cab, ladder on the roof, light bar. Faces +x.
Node {
    id: v
    property bool lightsOn: false
    property real flash: 0

    component Part: Model {
        id: part
        property color color: "#d7262e"
        property real sx: 10
        property real sy: 10
        property real sz: 10
        property real glow: 0
        source: "#Cube"
        pickable: true
        scale: Qt.vector3d(sx / 100, sy / 100, sz / 100)
        materials: PrincipledMaterial {
            baseColor: part.color
            metalness: 0.3
            roughness: 0.4
            emissiveFactor: Qt.vector3d(part.glow * part.color.r, part.glow * part.color.g, part.glow * part.color.b)
        }
    }
    component Wheel: Model {
        source: "#Cylinder"
        pickable: true
        y: 2.6
        eulerRotation.x: 90
        scale: Qt.vector3d(0.052, 0.025, 0.052)
        materials: PrincipledMaterial { baseColor: "#15181d"; roughness: 0.9 }
    }

    Part { x: -2; y: 7; sx: 26; sy: 9; sz: 11.5 }                       // body
    Part { x: 12.5; y: 6.5; sx: 7; sy: 8; sz: 11.2; color: "#c81f27" }   // cab
    Part { x: 15.9; y: 8.2; sx: 0.4; sy: 3.4; sz: 9.5; color: "#1b2533" } // windscreen
    Part { x: -2; y: 3.4; sx: 32; sy: 1.6; sz: 12; color: "#e8e8e8" }    // white band
    // ladder
    Part { x: -3; y: 12.4; sx: 26; sy: 1; sz: 1; color: "#c9ced6"; z: 2.6 }
    Part { x: -3; y: 12.4; sx: 26; sy: 1; sz: 1; color: "#c9ced6"; z: -2.6 }
    Repeater3D {
        model: 7
        delegate: Part {
            required property int index
            x: -14 + index * 4; y: 12.4; sx: 0.6; sy: 0.6; sz: 5.2; color: "#c9ced6"
        }
    }
    // light bar
    Part { x: 12.5; y: 11.2; sx: 3; sy: 1.2; sz: 4.4; color: "#ff2b2b"; glow: v.lightsOn ? 3 * v.flash : 0.2 }
    Part { x: 12.5; y: 11.2; z: 3.4; sx: 3; sy: 1.2; sz: 2.4; color: "#3c7bff"; glow: v.lightsOn ? 3 * (1 - v.flash) : 0.2 }
    // headlights
    Part { x: 16.1; y: 5; z: 3.8; sx: 0.4; sy: 1.4; sz: 2; color: "#fff4d6"; glow: 1.2 }
    Part { x: 16.1; y: 5; z: -3.8; sx: 0.4; sy: 1.4; sz: 2; color: "#fff4d6"; glow: 1.2 }

    Wheel { x: 10; z: 5.6 }
    Wheel { x: 10; z: -5.6 }
    Wheel { x: -8; z: 5.6 }
    Wheel { x: -8; z: -5.6 }
    Wheel { x: -13; z: 5.6 }
    Wheel { x: -13; z: -5.6 }
}
