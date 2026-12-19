import QtQuick
import QtQuick3D

// Orbit camera: yaw node > pitch node > camera at `distance`.
// Nesting the rotations keeps the maths simple: rotate, then tilt, then back off.
Node {
    id: rig

    // Extent of the city (scene units) and the overview target.
    property real span: 1400
    property real worldWidth: 1400
    property real worldDepth: 860
    property real homeX: 0
    property real homeZ: 30
    readonly property real scaleK: span / 1400

    property real yaw: -18
    property real pitch: -50
    property real distance: 1500
    property real targetX: 0
    property real targetZ: 30
    readonly property alias camera: cam

    readonly property real minDistance: 160
    readonly property real maxDistance: 2600 * scaleK

    position: Qt.vector3d(targetX, 0, targetZ)
    eulerRotation.y: yaw

    // Smooth moves for "focus" and "overview"; direct dragging is immediate.
    property bool animateTarget: false
    Timer { id: animOff; interval: 520; onTriggered: rig.animateTarget = false }
    Behavior on targetX { enabled: rig.animateTarget; NumberAnimation { duration: 450; easing.type: Easing.OutCubic } }
    Behavior on targetZ { enabled: rig.animateTarget; NumberAnimation { duration: 450; easing.type: Easing.OutCubic } }
    Behavior on distance { NumberAnimation { duration: 250; easing.type: Easing.OutCubic } }

    Node {
        eulerRotation.x: rig.pitch
        PerspectiveCamera {
            id: cam
            z: rig.distance
            fieldOfView: 38
            clipNear: 4
            clipFar: 9000 * rig.scaleK
        }
    }

    function rotate(dx, dy) {
        yaw -= dx * 0.28
        pitch = Math.max(-88, Math.min(-10, pitch - dy * 0.22))
    }

    // Drag the ground: move the orbit target in the plane of the map.
    function pan(dx, dy) {
        const k = distance / 900
        const r = yaw * Math.PI / 180
        const rightX = Math.cos(r), rightZ = -Math.sin(r)
        const fwdX = -Math.sin(r), fwdZ = -Math.cos(r)
        const nx = targetX - (dx * rightX - dy * fwdX) * k
        const nz = targetZ - (dx * rightZ - dy * fwdZ) * k
        setTarget(nx, nz, false)
    }

    function zoom(wheelDelta) {
        distance = Math.max(minDistance, Math.min(maxDistance, distance * Math.pow(0.88, wheelDelta / 120)))
    }

    function setTarget(x, z, animated) {
        if (animated) {
            animateTarget = true
            animOff.restart()
        }
        const hx = worldWidth / 2 + 100, hz = worldDepth / 2 + 90
        targetX = Math.max(homeX - hx, Math.min(homeX + hx, x))
        targetZ = Math.max(homeZ - 30 - hz, Math.min(homeZ - 30 + hz, z))
    }

    function focus(x, z) {
        setTarget(x, z, true)
        if (distance > 760)
            distance = 760
    }

    function reset() {
        yaw = -18
        pitch = -50
        distance = 1500 * scaleK
        setTarget(homeX, homeZ, true)
    }
}
