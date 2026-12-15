import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Basic
import DeadReckoning

// Right panel: details of the selected entity, read from the C++ model via
// controller.selection (rebuilt whenever the displayed city changes).
GlassPanel {
    id: panel
    required property SimulationController controller
    signal focusRequested(string entityId)

    readonly property var sel: controller.selection
    readonly property bool hasSelection: sel.entityId !== undefined

    ColumnLayout {
        anchors.fill: parent
        spacing: 8

        PanelTitle { text: "Selected entity" }

        Column {
            visible: !panel.hasSelection
            Layout.fillWidth: true
            spacing: 6
            Text {
                width: parent.width; wrapMode: Text.WordWrap
                text: "Nothing selected"
                color: Theme.mist; font.family: Theme.font; font.pixelSize: 15; font.weight: Font.DemiBold
            }
            Text {
                width: parent.width; wrapMode: Text.WordWrap
                text: "Click a building, road or emergency vehicle in the city to inspect it.\n\n"
                      + "Left drag: rotate\nRight drag / Shift+drag: pan\nWheel: zoom\nHome: overview"
                color: Theme.steel; font.family: Theme.font; font.pixelSize: 12; lineHeight: 1.2
            }
        }

        // Header
        RowLayout {
            visible: panel.hasSelection
            Layout.fillWidth: true
            spacing: 10
            Rectangle {
                Layout.preferredWidth: 42; Layout.preferredHeight: 42; radius: 8
                color: Qt.rgba(0.125, 0.72, 0.835, 0.15)
                border.color: Theme.cyan
                Text {
                    anchors.centerIn: parent
                    // Utility facilities are buildings too; their IDs start with "U-".
                    text: panel.sel.kind === "Road" ? "R"
                          : panel.sel.kind === "Building" ? (panel.controller.selectedId.startsWith("U-") ? "U" : "B")
                          : "V"
                    color: Theme.cyan; font.family: Theme.font; font.pixelSize: 18; font.weight: Font.Bold
                }
            }
            Column {
                Layout.fillWidth: true
                Text {
                    width: parent.width; elide: Text.ElideRight
                    text: panel.sel.title || ""
                    color: Theme.mist; font.family: Theme.font; font.pixelSize: 16; font.weight: Font.Bold
                }
                Text {
                    width: parent.width; elide: Text.ElideRight
                    text: (panel.sel.subtitle || "") + (panel.controller.historical ? "  \u00B7  historical state" : "")
                    color: panel.controller.historical ? Theme.orange : Theme.steel
                    font.family: Theme.font; font.pixelSize: 11
                }
            }
        }

        Rectangle { visible: panel.hasSelection; Layout.fillWidth: true; height: 1; color: Theme.line }

        // Property rows
        ListView {
            visible: panel.hasSelection
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 6
            interactive: contentHeight > height
            model: panel.sel.rows || []
            delegate: RowLayout {
                required property var modelData
                width: ListView.view.width
                spacing: 8
                Text {
                    Layout.preferredWidth: 104
                    Layout.alignment: Qt.AlignTop
                    text: modelData.label
                    color: Theme.steel; font.family: Theme.font; font.pixelSize: 11
                    wrapMode: Text.WordWrap
                }
                Text {
                    Layout.fillWidth: true
                    text: modelData.value
                    color: Theme.toneColor(modelData.tone)
                    font.family: Theme.font; font.pixelSize: 12; font.weight: Font.DemiBold
                    wrapMode: Text.WordWrap
                }
            }
        }

        DrButton {
            visible: panel.hasSelection
            Layout.fillWidth: true
            text: "Focus camera"
            onClicked: panel.focusRequested(panel.sel.entityId)
        }
    }
}
