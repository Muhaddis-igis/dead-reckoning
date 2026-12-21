import QtQuick
import QtQuick3D
import QtQuick3D.Helpers
import QtQuick.Effects
import DeadReckoning

// The 3D city. Everything selectable comes from the controller's models;
// clicking resolves the picked 3D object back to its C++ entity ID.
Item {
    id: root

    required property SimulationController controller
    property alias view: view
    property alias rig: rig
    // Screen rectangle not covered by panels; markers outside it are hidden.
    property rect markerArea: Qt.rect(0, 0, width, height)
    // Size of the city in scene units: fog, shadows and camera limits follow it.
    readonly property var world: controller.world
    readonly property real span: Math.max(1400, world.width || 1400, world.height || 0)

    // halfWidth keeps a marker's full width (badge or label) inside the area.
    function inMarkerArea(p, halfWidth) {
        const hw = halfWidth || 0
        return p.z > 0 && p.x - hw >= markerArea.x && p.x + hw <= markerArea.x + markerArea.width
               && p.y >= markerArea.y && p.y <= markerArea.y + markerArea.height
    }

    // A new city (built-in or imported) starts from its overview.
    Connections {
        target: root.controller
        function onSceneryChanged() { rig.reset() }
    }

    function focusOn(id) {
        const p = controller.scenePositionOf(id)
        if (p.x !== undefined)
            rig.focus(p.x, p.z)
    }

    View3D {
        id: view
        anchors.fill: parent
        camera: rig.camera

        environment: ExtendedSceneEnvironment {
            backgroundMode: SceneEnvironment.Color
            clearColor: "#0a1322"
            antialiasingMode: SceneEnvironment.MSAA
            antialiasingQuality: SceneEnvironment.High
            tonemapMode: SceneEnvironment.TonemapModeFilmic
            exposure: 1.15
            aoEnabled: true
            aoStrength: 45
            aoDistance: 9
            aoSoftness: 40
            glowEnabled: true
            glowStrength: 1.15
            glowIntensity: 0.9
            glowBloom: 0.35
            glowHDRMinimumValue: 1.0
            glowLevel: ExtendedSceneEnvironment.GlowLevel.One | ExtendedSceneEnvironment.GlowLevel.Two
                       | ExtendedSceneEnvironment.GlowLevel.Three
            fog: Fog {
                enabled: true
                color: "#0a1322"
                depthEnabled: true
                depthNear: root.span
                depthFar: root.span * 2.6
            }
            // Historical view: desaturated, slightly warm and vignetted.
            // The historical colour grade is applied in 2D (see layer below):
            // the colour-adjustment pass of ExtendedSceneEnvironment rendered
            // the scene black on Qt 6.8.3 / MinGW.
        }

        // Historical view: desaturated and slightly darker.
        layer.enabled: root.controller.historical
        layer.effect: MultiEffect {
            saturation: -0.7
            brightness: -0.06
            contrast: 0.05
        }

        OrbitRig {
            id: rig
            span: root.span
            worldWidth: root.world.width || 1400
            worldDepth: root.world.height || 860
            homeX: root.world.cx || 0
            homeZ: (root.world.cz || 0) + (root.world.imported ? 0 : 30)
        }

        // Moonlight with shadows, plus a cool fill light.
        DirectionalLight {
            eulerRotation: Qt.vector3d(-52, -38, 0)
            color: "#b4c8f0"
            ambientColor: "#1d2a40"
            brightness: 0.85
            castsShadow: true
            shadowMapQuality: Light.ShadowMapQualityVeryHigh
            shadowFactor: 55
            shadowMapFar: root.span * 2.9
            pcfFactor: 2
            csmNumSplits: 2
        }
        DirectionalLight {
            eulerRotation: Qt.vector3d(-30, 140, 0)
            color: "#3d5f8f"
            brightness: 0.35
        }

        Scenery { scenery: root.controller.scenery }

        Repeater3D {
            model: root.controller.roads
            delegate: RoadNode {
                entityId: model.entityId
                path: model.path
                mid: model.mid
                startCap: model.startCap
                endCap: model.endCap
                roadLength: model.length
                roadWidth: model.width
                condition: model.condition
                blocked: model.blocked
                incidentType: model.incidentType
                selected: root.controller.selectedId === model.entityId
            }
        }

        Repeater3D {
            model: root.controller.buildings
            delegate: BuildingNode {
                entityId: model.entityId
                name: model.name
                buildingType: model.buildingType
                x: model.cx
                z: model.cz
                w: model.width
                d: model.depth
                h: model.height
                condition: model.condition
                integrity: model.integrity
                isUtility: model.isUtility
                service: model.service
                serviceOnline: model.serviceOnline
                serviceRadius: model.serviceRadius
                incidentType: model.incidentType
                severity: model.severity
                variant: model.variant
                outline: model.outline
                inner: model.inner
                boxX: model.boxX
                boxZ: model.boxZ
                selected: root.controller.selectedId === model.entityId
            }
        }

        Repeater3D {
            model: root.controller.vehicles
            delegate: VehicleNode {
                entityId: model.entityId
                vehicleClass: model.vehicleClass
                status: model.status
                x: model.x
                z: model.z
                heading: model.heading
                selected: root.controller.selectedId === model.entityId
            }
        }

        Repeater3D {
            model: root.controller.vehicles
            delegate: RouteLine {
                visible: model.moving
                route: model.route
                returning: model.status === "Returning"
            }
        }
    }

    // --- camera and selection input --------------------------------------------------
    // Left drag: rotate. Right or middle drag (or Shift + left): pan.
    // Wheel: zoom. Left click without dragging: select what is under the cursor.
    MouseArea {
        id: input
        anchors.fill: view
        acceptedButtons: Qt.LeftButton | Qt.RightButton | Qt.MiddleButton
        hoverEnabled: false
        property real lastX: 0
        property real lastY: 0
        property real travel: 0
        property bool panning: false

        onPressed: (mouse) => {
            lastX = mouse.x; lastY = mouse.y; travel = 0
            panning = mouse.button !== Qt.LeftButton || (mouse.modifiers & Qt.ShiftModifier)
        }
        onPositionChanged: (mouse) => {
            const dx = mouse.x - lastX, dy = mouse.y - lastY
            lastX = mouse.x; lastY = mouse.y
            travel += Math.abs(dx) + Math.abs(dy)
            if (panning) rig.pan(dx, dy); else rig.rotate(dx, dy)
        }
        // [CS-212: Event-driven programming] QML mouse handler: a click selects the entity under the cursor
        onReleased: (mouse) => {
            if (mouse.button === Qt.LeftButton && travel < 5)
                root.pickAt(mouse.x, mouse.y)
        }
        onWheel: (wheel) => rig.zoom(wheel.angleDelta.y)
    }

    function pickAt(px, py) {
        const result = view.pick(px, py)
        let node = result.objectHit
        // Walk up from the hit part (wheel, roof, ...) to the entity node.
        while (node && node.entityId === undefined)
            node = node.parent
        controller.select(node ? node.entityId : "")
    }

    // Keyboard: WASD / arrows pan, Q/E rotate, +/- zoom, Home = overview.
    focus: true
    // [CS-212: Event-driven programming] keyboard handler
    Keys.onPressed: (event) => {
        switch (event.key) {
        case Qt.Key_W: case Qt.Key_Up: rig.pan(0, 30); break
        case Qt.Key_S: case Qt.Key_Down: rig.pan(0, -30); break
        case Qt.Key_A: case Qt.Key_Left: rig.pan(30, 0); break
        case Qt.Key_D: case Qt.Key_Right: rig.pan(-30, 0); break
        case Qt.Key_Q: rig.rotate(-25, 0); break
        case Qt.Key_E: rig.rotate(25, 0); break
        case Qt.Key_Plus: case Qt.Key_Equal: rig.zoom(120); break
        case Qt.Key_Minus: rig.zoom(-120); break
        case Qt.Key_Home: rig.reset(); break
        default: return
        }
        event.accepted = true
    }

    // --- floating markers (screen space, follow the 3D positions) ---------------------
    Item {
        id: overlay
        anchors.fill: view
        property int frame: 0
        FrameAnimation { running: true; onTriggered: overlay.frame++ }

        function project(x, y, z) {
            frame // re-evaluate every frame (camera or object moved)
            return view.mapFrom3DScene(Qt.vector3d(x, y, z))
        }

        Repeater {
            model: root.controller.incidents
            delegate: MapMarker {
                readonly property vector3d sp: overlay.project(model.x, model.markerY, model.z)
                kind: "incident"
                incidentType: model.type
                label: model.entityId + "  " + model.targetName
                selected: root.controller.selectedId === model.targetId
                visible: root.inMarkerArea(sp, halfExtent)
                x: sp.x - width / 2
                y: sp.y - height - 8
                z: 5
                onClicked: { root.controller.select(model.targetId); root.focusOn(model.targetId) }
            }
        }
        Repeater {
            model: root.controller.vehicles
            delegate: MapMarker {
                readonly property vector3d sp: overlay.project(model.x, 22, model.z)
                kind: "vehicle"
                vehicleClass: model.vehicleClass
                status: model.status
                label: model.name + "  -  " + model.status
                selected: root.controller.selectedId === model.entityId
                visible: root.inMarkerArea(sp, halfExtent)
                x: sp.x - width / 2
                y: sp.y - height - 6
                onClicked: root.controller.select(model.entityId)
            }
        }
    }
}
