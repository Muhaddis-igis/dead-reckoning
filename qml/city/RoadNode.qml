import QtQuick
import QtQuick3D
import DeadReckoning

// One road segment of the City model, laid along its local x axis.
Node {
    id: r

    property string entityId
    property real length: 300
    property real roadWidth: 26
    property real angle: 0
    property string condition: "Normal"
    property bool blocked: false
    property string incidentType
    property bool selected: false

    eulerRotation.y: -angle

    Model {
        source: "#Cube"
        pickable: true
        y: 0.5
        scale: Qt.vector3d(r.length / 100, 0.01, r.roadWidth / 100)
        materials: PrincipledMaterial {
            baseColor: r.condition === "Damaged" ? "#8a7a70" : (r.condition === "Accident" ? "#c9a0a0" : "#ffffff")
            baseColorMap: Texture {
                source: Theme.texture("road.png")
                scaleU: r.length / 64
                scaleV: 1
                tilingModeHorizontal: Texture.Repeat
                generateMipmaps: true
                mipFilter: Texture.Linear
            }
            roughness: 0.92
        }
    }

    // Closed road: red/white barriers across both ends.
    Repeater3D {
        model: r.blocked ? 2 : 0
        delegate: Node {
            required property int index
            x: (index === 0 ? -1 : 1) * (r.length / 2 - 26)
            Repeater3D {
                model: 4
                delegate: Model {
                    required property int index
                    source: "#Cube"
                    y: 5
                    z: -r.roadWidth * 0.375 + index * r.roadWidth * 0.25
                    scale: Qt.vector3d(0.025, 0.06, r.roadWidth * 0.24 / 100)
                    materials: PrincipledMaterial {
                        baseColor: index % 2 ? "#f4f4f4" : "#e0262e"
                        emissiveFactor: index % 2 ? Qt.vector3d(0.2, 0.2, 0.2) : Qt.vector3d(0.6, 0.05, 0.05)
                    }
                }
            }
        }
    }

    AccidentEffect {
        visible: r.incidentType === "accident"
        active: visible
        roadWidth: r.roadWidth
    }

    FailureEffect {
        visible: r.condition === "Damaged"
        active: visible
        mode: "road"
        roadWidth: r.roadWidth
    }

    SelectionMarker {
        visible: r.selected
        sizeX: r.length
        sizeZ: r.roadWidth
        height: 4
        pad: 4
    }
}
