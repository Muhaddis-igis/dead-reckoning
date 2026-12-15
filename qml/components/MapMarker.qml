import QtQuick
import DeadReckoning

// Screen-space marker that floats above a 3D object (positioned by
// CityScene with View3D.mapFrom3DScene). Two looks:
//   kind "vehicle":  white badge with a unit silhouette and a status bar
//   kind "incident": hexagon in the incident colour with a pulsing ring
Item {
    id: m

    property string kind: "vehicle"
    property string vehicleClass: "FireTruck"
    property string status: "Available"
    property string incidentType: "fire"
    property string label
    property bool selected: false
    signal clicked()

    width: kind === "vehicle" ? 46 : 40
    height: kind === "vehicle" ? 40 : 46

    // Half the on-screen width including the label, so CityScene can keep the
    // whole marker clear of the panels.
    readonly property real halfExtent: Math.max(width, (selected && label.length > 0) ? labelBox.width : 0) / 2

    readonly property color accent: kind === "vehicle"
        ? (vehicleClass === "FireTruck" ? "#D7262E" : vehicleClass === "Ambulance" ? "#E8EDF2" : "#F2A23A")
        : Theme.typeColor(incidentType)
    readonly property color statusColor: status === "Available" ? Theme.ok
                                       : status === "At Scene" ? Theme.orange
                                       : status === "Returning" ? Theme.steel : Theme.cyan

    // Stem down to the object
    Rectangle {
        x: m.width / 2 - 1; y: m.height - 6
        width: 2; height: 10
        color: m.kind === "vehicle" ? m.statusColor : m.accent
    }
    Rectangle {
        x: m.width / 2 - 4; y: m.height + 2
        width: 8; height: 8; radius: 4
        color: m.kind === "vehicle" ? m.statusColor : m.accent
    }

    // --- vehicle badge -------------------------------------------------------------
    Rectangle {
        visible: m.kind === "vehicle"
        width: 46; height: 32; radius: 5
        color: m.vehicleClass === "Ambulance" ? "#F4F6F8" : m.accent
        border.color: m.selected ? Theme.cyan : "#F4F6F8"
        border.width: m.selected ? 3 : 2
        Canvas {
            anchors.fill: parent
            anchors.margins: 6
            property string cls: m.vehicleClass
            onClsChanged: requestPaint()
            onPaint: {
                const c = getContext("2d")
                c.reset()
                const dark = m.vehicleClass === "Ambulance" ? "#C81E2A" : "#FFFFFF"
                c.fillStyle = dark
                // body + cab silhouette facing right
                c.fillRect(0, 4, width * 0.66, height - 9)
                c.fillRect(width * 0.68, 8, width * 0.3, height - 13)
                c.fillStyle = m.vehicleClass === "Ambulance" ? "#F4F6F8" : m.accent
                if (m.vehicleClass === "Ambulance") { // cross on the box
                    c.fillRect(width * 0.25, 7, 4, 9)
                    c.fillRect(width * 0.25 - 2.5, 9.5, 9, 4)
                } else if (m.vehicleClass === "FireTruck") { // ladder
                    c.fillRect(2, 6, width * 0.6, 2)
                }
                c.fillStyle = "#1B2533"
                c.beginPath(); c.arc(width * 0.2, height - 3, 3, 0, Math.PI * 2); c.fill()
                c.beginPath(); c.arc(width * 0.8, height - 3, 3, 0, Math.PI * 2); c.fill()
            }
        }
        Rectangle { // status bar
            anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom
            anchors.margins: 2
            height: 3; radius: 1.5
            color: m.statusColor
        }
    }

    // --- incident hexagon ------------------------------------------------------------
    Item {
        visible: m.kind === "incident"
        width: 40; height: 44
        Rectangle { // pulsing ring
            anchors.centerIn: parent
            width: 40; height: 40; radius: 20
            color: "transparent"
            border.color: m.accent
            border.width: 2
            SequentialAnimation on scale {
                running: m.kind === "incident"; loops: Animation.Infinite
                NumberAnimation { from: 1.0; to: 1.9; duration: 1100; easing.type: Easing.OutQuad }
            }
            SequentialAnimation on opacity {
                running: m.kind === "incident"; loops: Animation.Infinite
                NumberAnimation { from: 0.9; to: 0.0; duration: 1100 }
            }
        }
        Canvas {
            anchors.fill: parent
            property string type: m.incidentType
            property bool sel: m.selected
            onTypeChanged: requestPaint()
            onSelChanged: requestPaint()
            onPaint: {
                const c = getContext("2d")
                c.reset()
                const cx = width / 2, cy = height / 2, r = 19
                c.beginPath()
                for (let i = 0; i < 6; ++i) {
                    const a = Math.PI / 6 + i * Math.PI / 3
                    const px = cx + r * Math.cos(a), py = cy + r * Math.sin(a)
                    if (i === 0) c.moveTo(px, py); else c.lineTo(px, py)
                }
                c.closePath()
                c.fillStyle = "#F4F6F8"
                c.fill()
                c.lineWidth = m.selected ? 4 : 2.5
                c.strokeStyle = m.selected ? Theme.cyan : m.accent
                c.stroke()
                c.fillStyle = m.accent
                c.strokeStyle = m.accent
                if (m.incidentType === "fire") { // flame
                    c.beginPath()
                    c.moveTo(cx, cy - 11)
                    c.bezierCurveTo(cx + 9, cy - 2, cx + 8, cy + 10, cx, cy + 10)
                    c.bezierCurveTo(cx - 8, cy + 10, cx - 9, cy - 1, cx - 3, cy - 5)
                    c.bezierCurveTo(cx - 3, cy, cx, cy + 1, cx, cy - 11)
                    c.fill()
                } else if (m.incidentType === "accident") { // two crossed cars
                    c.save(); c.translate(cx, cy); c.rotate(0.5); c.fillRect(-9, -4, 18, 8); c.restore()
                    c.save(); c.translate(cx, cy); c.rotate(-0.7); c.fillRect(-9, -4, 18, 8); c.restore()
                } else { // lightning bolt
                    c.beginPath()
                    c.moveTo(cx + 3, cy - 12); c.lineTo(cx - 7, cy + 2); c.lineTo(cx - 1, cy + 2)
                    c.lineTo(cx - 4, cy + 12); c.lineTo(cx + 7, cy - 3); c.lineTo(cx + 1, cy - 3)
                    c.closePath(); c.fill()
                }
            }
        }
    }

    // Label under the marker when selected
    Rectangle {
        id: labelBox
        visible: m.selected && m.label.length > 0
        anchors.horizontalCenter: parent.horizontalCenter
        y: -24
        width: lbl.implicitWidth + 14; height: 20; radius: 4
        color: Theme.panel
        border.color: Theme.cyan
        Text { id: lbl; anchors.centerIn: parent; text: m.label; color: Theme.mist; font.family: Theme.font; font.pixelSize: 11 }
    }

    MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: m.clicked() }
}
