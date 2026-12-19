import QtQuick
import QtQuick3D
import DeadReckoning

// One road of the City model: a textured ribbon along its centre line
// (straight in the built-in city, following the mapped course for imported
// roads). Incident effects sit on the road's longest straight piece.
Node {
    id: r

    property string entityId
    property var path: []                 // x0, z0, x1, z1, ... (scene units)
    property var mid: ({ x: 0, z: 0, angle: 0, length: 100 })
    property var startCap: ({ x: 0, z: 0, angle: 0 })
    property var endCap: ({ x: 0, z: 0, angle: 0 })
    property real roadLength: 300
    property real roadWidth: 26
    property string condition: "Normal"
    property bool blocked: false
    property string incidentType
    property bool selected: false

    Model {
        pickable: true
        geometry: RoadGeometry { path: r.path; roadWidth: r.roadWidth }
        materials: PrincipledMaterial {
            baseColor: r.condition === "Damaged" ? "#8a7a70" : (r.condition === "Accident" ? "#c9a0a0" : "#ffffff")
            baseColorMap: Texture {
                source: Theme.texture("road.png")
                tilingModeHorizontal: Texture.Repeat
                generateMipmaps: true
                mipFilter: Texture.Linear
            }
            roughness: 0.92
        }
    }

    // Selection: a glowing band slightly wider than the road, along its whole course.
    Model {
        visible: r.selected
        y: 0.6
        geometry: RoadGeometry { path: r.path; roadWidth: r.roadWidth + 10; joints: false }
        materials: PrincipledMaterial {
            baseColor: Qt.rgba(0.125, 0.72, 0.835, 0.35 + 0.2 * pulse.v)
            emissiveFactor: Qt.vector3d(0.1, 0.7, 0.9)
            alphaMode: PrincipledMaterial.Blend
            lighting: PrincipledMaterial.NoLighting
            depthDrawMode: Material.NeverDepthDraw
            cullMode: Material.NoCulling
        }
        QtObject {
            id: pulse
            property real v: 0
            SequentialAnimation on v {
                running: r.selected
                loops: Animation.Infinite
                NumberAnimation { to: 1; duration: 700; easing.type: Easing.InOutSine }
                NumberAnimation { to: 0; duration: 700; easing.type: Easing.InOutSine }
            }
        }
    }

    // Closed road: red/white barriers across both ends.
    component Barrier: Node {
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
    Barrier { visible: r.blocked; x: r.startCap.x; z: r.startCap.z; eulerRotation.y: -r.startCap.angle }
    Barrier { visible: r.blocked; x: r.endCap.x; z: r.endCap.z; eulerRotation.y: -r.endCap.angle }

    Node {
        x: r.mid.x
        z: r.mid.z
        eulerRotation.y: -r.mid.angle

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
    }
}
