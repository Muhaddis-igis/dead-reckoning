import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Basic
import DeadReckoning

// Bottom panel: chronological event history and the reconstruction timeline.
// Clicking an event (or scrubbing the timeline) rebuilds the city as it was
// right after that event; "Return to latest" goes back to the live state.
GlassPanel {
    id: panel
    required property SimulationController controller
    accent: controller.historical ? Theme.orange : Theme.cyan
    padding: 12

    readonly property int n: controller.history.count
    readonly property int cursor: controller.historical ? controller.historicalIndex : n - 1

    ColumnLayout {
        anchors.fill: parent
        spacing: 6

        RowLayout {
            Layout.fillWidth: true
            PanelTitle { text: "Event history & timeline"; accent: panel.accent }
            Text {
                text: panel.n + " recorded events"
                color: Theme.steel; font.family: Theme.font; font.pixelSize: 11
            }
            Item { Layout.fillWidth: true }
            Text {
                text: panel.controller.historical
                      ? "Viewing the city after event #" + (panel.controller.historicalIndex + 1) + ". The live simulation keeps running."
                      : "Click an event or drag along the timeline to reconstruct an earlier state."
                color: panel.controller.historical ? Theme.orange : Theme.steel
                font.family: Theme.font; font.pixelSize: 11
            }
            DrButton {
                text: "Return to latest"
                style: "primary"
                enabled: panel.controller.historical
                implicitHeight: 28
                Layout.preferredWidth: 130
                onClicked: panel.controller.returnToLatest()
            }
        }

        // Timeline scrubber: one tick per event, coloured by type.
        Item {
            id: timeline
            Layout.fillWidth: true
            Layout.preferredHeight: 30
            function indexAt(px) {
                if (panel.n <= 1) return panel.n - 1
                return Math.max(0, Math.min(panel.n - 1, Math.round(px / width * (panel.n - 1))))
            }
            function xOf(i) { return panel.n <= 1 ? width / 2 : i / (panel.n - 1) * width }

            Rectangle { anchors.verticalCenter: parent.verticalCenter; width: parent.width; height: 4; radius: 2; color: Theme.deepBlue }
            Rectangle {
                anchors.verticalCenter: parent.verticalCenter
                width: panel.n > 0 ? timeline.xOf(panel.cursor) : 0
                height: 4; radius: 2
                color: panel.controller.historical ? Theme.orange : Theme.cyan
            }
            Repeater {
                model: panel.controller.history
                delegate: Rectangle {
                    x: timeline.xOf(model.index) - width / 2
                    anchors.verticalCenter: parent.verticalCenter
                    width: model.index === panel.cursor ? 12 : 8
                    height: width; radius: width / 2
                    color: model.index > panel.cursor ? Theme.deepBlue : Theme.typeColor(model.type)
                    border.color: model.index === panel.cursor ? Theme.mist : "transparent"
                    border.width: 2
                }
            }
            MouseArea {
                anchors.fill: parent
                enabled: panel.n > 0
                cursorShape: Qt.PointingHandCursor
                property int last: -2
                onPressed: (m) => { last = -2; scrub(m.x) }
                onPositionChanged: (m) => scrub(m.x)
                function scrub(px) {
                    const i = timeline.indexAt(px)
                    if (i !== last && i >= 0) { last = i; panel.controller.reconstruct(i) }
                }
            }
        }

        // Header row of the table
        RowLayout {
            Layout.fillWidth: true
            spacing: 10
            Repeater {
                model: [["#", 34], ["Time", 50], ["Event", 150], ["Affected entity", 200], ["Description", -1]]
                delegate: Text {
                    required property var modelData
                    text: modelData[0].toUpperCase()
                    Layout.preferredWidth: modelData[1] > 0 ? modelData[1] : -1
                    Layout.fillWidth: modelData[1] < 0
                    color: Theme.steel; font.family: Theme.font; font.pixelSize: 9; font.letterSpacing: 1.2
                }
            }
        }

        ListView {
            id: list
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            model: panel.controller.history
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }
            onCountChanged: if (!panel.controller.historical) Qt.callLater(positionViewAtEnd)
            // Keep the reconstructed event in view (or the newest one in live mode).
            Connections {
                target: panel
                function onCursorChanged() {
                    if (panel.controller.historical)
                        Qt.callLater(() => list.positionViewAtIndex(panel.cursor, ListView.Contain))
                    else
                        Qt.callLater(list.positionViewAtEnd)
                }
            }
            delegate: Rectangle {
                width: ListView.view.width - 8
                height: 24
                radius: 4
                readonly property bool isCursor: panel.controller.historical && model.index === panel.cursor
                readonly property bool future: panel.controller.historical && model.index > panel.cursor
                color: isCursor ? Qt.rgba(0.94, 0.47, 0.2, 0.28) : (hover.containsMouse ? Qt.rgba(0.137, 0.235, 0.333, 0.6) : "transparent")
                opacity: future ? 0.38 : 1.0
                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 0
                    spacing: 10
                    Text { text: model.seq; Layout.preferredWidth: 34; color: Theme.steel; font.family: Theme.mono; font.pixelSize: 12 }
                    Text { text: model.time; Layout.preferredWidth: 50; color: Theme.mist; font.family: Theme.mono; font.pixelSize: 12 }
                    Row {
                        Layout.preferredWidth: 150
                        spacing: 6
                        Rectangle { width: 8; height: 8; radius: 4; anchors.verticalCenter: parent.verticalCenter; color: Theme.typeColor(model.type) }
                        Text { text: model.typeLabel; color: Theme.typeColor(model.type); font.family: Theme.font; font.pixelSize: 12; font.weight: Font.DemiBold }
                    }
                    Text { text: model.targetName + "  (" + model.targetId + ")"; Layout.preferredWidth: 200; elide: Text.ElideRight
                           color: Theme.mist; font.family: Theme.font; font.pixelSize: 12 }
                    Text { text: model.description; Layout.fillWidth: true; elide: Text.ElideRight
                           color: Theme.steel; font.family: Theme.font; font.pixelSize: 12 }
                }
                MouseArea {
                    id: hover
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: panel.controller.reconstruct(model.index)
                }
            }
            Text {
                visible: list.count === 0
                anchors.centerIn: parent
                text: "No events yet. Start an incident to begin the record."
                color: Theme.steel; font.family: Theme.font; font.pixelSize: 12
            }
        }
    }
}
