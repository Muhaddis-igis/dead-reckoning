import QtQuick
import QtQuick3D
import DeadReckoning

// An emergency vehicle of the City model at its (interpolated) position.
Node {
    id: v

    property string entityId
    property string vehicleClass: "FireTruck"
    property string status: "Available"
    property real heading: 0
    property bool selected: false

    readonly property bool deployed: status === "Responding" || status === "At Scene"

    eulerRotation.y: -heading

    property real flash: 0
    SequentialAnimation on flash {
        running: v.deployed
        loops: Animation.Infinite
        NumberAnimation { to: 1; duration: 140 }
        NumberAnimation { to: 0; duration: 140 }
    }

    Node {
        scale: Qt.vector3d(0.9, 0.9, 0.9)
        Loader3D {
            sourceComponent: v.vehicleClass === "FireTruck" ? fireEngine
                           : v.vehicleClass === "Ambulance" ? ambulance : repairTruck
        }
    }
    Component { id: fireEngine; FireEngineModel { lightsOn: v.deployed; flash: v.flash } }
    Component { id: ambulance; AmbulanceModel { lightsOn: v.deployed; flash: v.flash } }
    Component { id: repairTruck; RepairTruckModel { lightsOn: v.deployed; flash: v.flash } }

    // Status ring on the ground: green = available, cyan = moving, orange = at scene.
    Model {
        source: "#Cylinder"
        y: 1.2
        scale: Qt.vector3d(0.24, 0.004, 0.24)
        materials: PrincipledMaterial {
            baseColor: v.status === "Available" ? Theme.ok : (v.status === "At Scene" ? Theme.orange : Theme.cyan)
            emissiveFactor: v.status === "Available" ? Qt.vector3d(0.1, 0.5, 0.25)
                          : v.status === "At Scene" ? Qt.vector3d(0.9, 0.35, 0.1) : Qt.vector3d(0.08, 0.6, 0.8)
            opacity: 0.55
            alphaMode: PrincipledMaterial.Blend
            lighting: PrincipledMaterial.NoLighting
            depthDrawMode: Material.NeverDepthDraw
        }
    }
    // Light from the emergency lights onto the street.
    PointLight {
        y: 14
        color: v.flash > 0.5 ? "#ff3030" : "#3c7bff"
        brightness: v.deployed ? 0.7 : 0
        linearFade: 0.02
        quadraticFade: 0.001
    }

    SelectionMarker {
        visible: v.selected
        sizeX: 30
        sizeZ: 16
        height: 14
        pad: 6
    }
}
