import QtQuick
import QtQuick.Layouts
import DeadReckoning

// Top area: identity, simulation status and clock, run/pause and speed,
// scenario commands and the return-to-latest control.
GlassPanel {
    id: bar
    required property SimulationController controller
    signal newRequested()
    signal importRequested()
    signal openRequested()
    signal saveRequested()
    signal overviewRequested()

    height: 62
    padding: 10
    accent: controller.historical ? Theme.orange : Theme.cyan

    RowLayout {
        anchors.fill: parent
        spacing: 14

        // Identity
        Canvas {
            Layout.preferredWidth: 34; Layout.preferredHeight: 38
            onPaint: {
                const c = getContext("2d"); c.reset()
                const cx = width / 2, cy = height / 2, r = 16
                c.beginPath()
                for (let i = 0; i < 6; ++i) {
                    const a = Math.PI / 6 + i * Math.PI / 3
                    if (i === 0) c.moveTo(cx + r * Math.cos(a), cy + r * Math.sin(a))
                    else c.lineTo(cx + r * Math.cos(a), cy + r * Math.sin(a))
                }
                c.closePath(); c.lineWidth = 2.5; c.strokeStyle = Theme.cyan; c.stroke()
                c.beginPath(); c.arc(cx, cy - 2, 6, Math.PI, 0); c.lineTo(cx, cy + 9); c.closePath()
                c.fillStyle = Theme.orange; c.fill()
            }
        }
        Column {
            spacing: 0
            Text { text: "DEAD RECKONING"; color: Theme.mist; font.family: Theme.font; font.pixelSize: 17; font.weight: Font.Bold; font.letterSpacing: 2 }
            Text { text: "URBAN INCIDENT SIMULATION & RECONSTRUCTION"; color: Theme.steel; font.family: Theme.font; font.pixelSize: 9; font.letterSpacing: 1.6 }
        }

        Item { Layout.fillWidth: true }

        // Status + clock
        Rectangle {
            Layout.preferredHeight: 26
            Layout.preferredWidth: status.implicitWidth + 22
            radius: 13
            color: bar.controller.historical ? Theme.orange : Qt.rgba(0.24, 0.84, 0.55, 0.18)
            border.color: bar.controller.historical ? Theme.orange : Theme.ok
            Text {
                id: status
                anchors.centerIn: parent
                text: bar.controller.historical
                      ? "HISTORICAL  \u00B7  EVENT #" + (bar.controller.historicalIndex + 1)
                      : (bar.controller.running ? "\u25CF  LIVE" : "\u275A\u275A  PAUSED")
                color: bar.controller.historical ? Theme.navy : Theme.ok
                font.family: Theme.font; font.pixelSize: 11; font.weight: Font.Bold; font.letterSpacing: 1
            }
        }
        Column {
            Text {
                text: bar.controller.clockText
                color: bar.controller.historical ? Theme.orange : Theme.mist
                font.family: Theme.mono; font.pixelSize: 24; font.weight: Font.Bold
            }
            Text {
                visible: bar.controller.historical
                text: "live " + bar.controller.liveClockText
                color: Theme.steel; font.family: Theme.font; font.pixelSize: 10
            }
        }
        DrButton {
            text: bar.controller.running ? "\u275A\u275A  Pause" : "\u25B6  Run"
            Layout.preferredWidth: 92
            onClicked: bar.controller.running = !bar.controller.running
        }
        Row {
            spacing: 4
            Repeater {
                model: [1, 2, 4]
                delegate: DrButton {
                    required property int modelData
                    width: 40
                    text: modelData + "x"
                    checkedLook: bar.controller.speed === modelData
                    onClicked: bar.controller.speed = modelData
                }
            }
        }

        Item { Layout.fillWidth: true }

        DrButton {
            text: "Return to latest"
            style: bar.controller.historical ? "primary" : "ghost"
            enabled: bar.controller.historical
            Layout.preferredWidth: 130
            onClicked: bar.controller.returnToLatest()
        }
        DrButton { text: "Overview"; Layout.preferredWidth: 84; onClicked: bar.overviewRequested() }
        Rectangle { width: 1; Layout.preferredHeight: 30; color: Theme.line }
        DrButton { text: "Built-in"; Layout.preferredWidth: 70; onClicked: bar.newRequested() }
        DrButton { text: "Custom map"; checkedLook: bar.controller.world.imported === true; Layout.preferredWidth: 96; onClicked: bar.importRequested() }
        DrButton { text: "Load"; Layout.preferredWidth: 60; onClicked: bar.openRequested() }
        DrButton { text: "Save"; style: "accent"; Layout.preferredWidth: 60; onClicked: bar.saveRequested() }
        Column {
            Layout.preferredWidth: 120
            Text { text: bar.controller.scenarioName + (bar.controller.dirty ? " *" : ""); color: Theme.mist; font.family: Theme.font; font.pixelSize: 11; elide: Text.ElideMiddle; width: 120 }
            Text { text: bar.controller.eventCount + " events \u00B7 " + bar.controller.openIncidentCount + " open"; color: Theme.steel; font.family: Theme.font; font.pixelSize: 10 }
        }
    }
}
