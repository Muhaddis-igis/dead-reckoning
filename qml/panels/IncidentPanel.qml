import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Basic
import DeadReckoning

// Left panel: create incidents, follow open incidents, dispatch and resolve.
// Every rule check is done in C++ (targetCheck / candidates / exceptions);
// this panel only presents the answers and forwards requests.
GlassPanel {
    id: panel
    required property SimulationController controller
    signal focusRequested(string entityId)

    property int typeIndex: 0
    property int severity: 2
    property string selectedIncident: ""
    property var candidateUnits: []

    readonly property var types: [
        { key: "fire", label: "Fire", hint: "Building" },
        { key: "accident", label: "Road accident", hint: "Road" },
        { key: "failure", label: "Infrastructure failure", hint: "Utility or road" }
    ]
    readonly property var check: {
        controller.selection; controller.historical; controller.openIncidentCount
        return controller.targetCheck(typeIndex, controller.selectedId)
    }

    function refreshCandidates() {
        if (controller.incidents.indexOf(selectedIncident) < 0)
            selectedIncident = ""
        candidateUnits = selectedIncident === "" ? [] : controller.candidates(selectedIncident)
    }
    onSelectedIncidentChanged: refreshCandidates()
    Connections {
        target: panel.controller
        function onCityChanged() { panel.refreshCandidates() }
        function onViewModeChanged() { panel.refreshCandidates() }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 8

        PanelTitle { text: "Incident command"; accent: Theme.orange }

        // Incident type tiles
        RowLayout {
            Layout.fillWidth: true
            spacing: 6
            Repeater {
                model: panel.types
                delegate: Rectangle {
                    required property var modelData
                    required property int index
                    readonly property bool active: panel.typeIndex === index
                    Layout.fillWidth: true
                    Layout.preferredHeight: 58
                    radius: 7
                    color: active ? Qt.rgba(Theme.typeColor(modelData.key).r, Theme.typeColor(modelData.key).g,
                                            Theme.typeColor(modelData.key).b, 0.22) : Qt.rgba(0.137, 0.235, 0.333, 0.5)
                    border.color: active ? Theme.typeColor(modelData.key) : Theme.line
                    border.width: active ? 2 : 1
                    Column {
                        anchors.centerIn: parent
                        spacing: 3
                        MapMarker {
                            anchors.horizontalCenter: parent.horizontalCenter
                            kind: "incident"; incidentType: modelData.key
                            scale: 0.62; width: 40; height: 30
                            enabled: false
                        }
                        Text {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: modelData.label
                            color: Theme.mist; font.family: Theme.font; font.pixelSize: 10
                            width: 84; horizontalAlignment: Text.AlignHCenter; wrapMode: Text.WordWrap
                        }
                    }
                    MouseArea { anchors.fill: parent; onClicked: panel.typeIndex = index; cursorShape: Qt.PointingHandCursor }
                }
            }
        }

        // Severity
        RowLayout {
            Layout.fillWidth: true
            spacing: 4
            Text { text: "Severity"; color: Theme.steel; font.family: Theme.font; font.pixelSize: 11; Layout.preferredWidth: 56 }
            Repeater {
                model: ["Minor", "Major", "Critical"]
                delegate: DrButton {
                    required property string modelData
                    required property int index
                    Layout.fillWidth: true
                    implicitHeight: 28
                    text: modelData
                    checkedLook: panel.severity === index + 1
                    onClicked: panel.severity = index + 1
                }
            }
        }

        // Target
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: targetCol.implicitHeight + 16
            radius: 7
            color: Qt.rgba(0.04, 0.07, 0.12, 0.6)
            border.color: panel.check.valid ? Theme.ok : Theme.line
            Column {
                id: targetCol
                x: 10; y: 8; width: parent.width - 20
                spacing: 3
                Text {
                    text: "TARGET \u00B7 NEEDS A " + panel.types[panel.typeIndex].hint.toUpperCase()
                    color: Theme.steel; font.family: Theme.font; font.pixelSize: 9; font.letterSpacing: 1.2
                }
                Text {
                    width: parent.width
                    text: panel.controller.selection.title ? panel.controller.selection.title + "  (" + panel.controller.selectedId + ")"
                                                           : "Click a building or road in the city"
                    color: Theme.mist; font.family: Theme.font; font.pixelSize: 13; font.weight: Font.DemiBold
                    elide: Text.ElideRight
                }
                Text {
                    width: parent.width
                    text: panel.check.message
                    color: panel.check.valid ? Theme.ok : Theme.steel
                    font.family: Theme.font; font.pixelSize: 11; wrapMode: Text.WordWrap
                }
            }
        }
        DrButton {
            Layout.fillWidth: true
            implicitHeight: 38
            style: "primary"
            text: "INITIATE " + panel.types[panel.typeIndex].label.toUpperCase()
            enabled: panel.check.valid
            onClicked: {
                const target = panel.controller.selectedId
                if (panel.controller.initiateIncident(panel.typeIndex, target, panel.severity)) {
                    const n = panel.controller.incidents.count
                    panel.selectedIncident = n > 0 ? panel.controller.incidents.get(n - 1).entityId : ""
                }
            }
        }

        PanelTitle { text: "Open incidents  (" + panel.controller.incidents.count + ")"; Layout.topMargin: 6 }

        ListView {
            id: incidentList
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 80
            clip: true
            spacing: 5
            model: panel.controller.incidents
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }
            delegate: Rectangle {
                width: ListView.view.width - 4
                height: 52
                radius: 6
                readonly property bool current: panel.selectedIncident === model.entityId
                color: current ? Qt.rgba(0.125, 0.72, 0.835, 0.14) : Qt.rgba(0.04, 0.07, 0.12, 0.55)
                border.color: current ? Theme.cyan : Theme.line
                Rectangle { width: 4; height: parent.height - 12; radius: 2; x: 6; anchors.verticalCenter: parent.verticalCenter
                            color: Theme.typeColor(model.type) }
                Column {
                    x: 18; anchors.verticalCenter: parent.verticalCenter
                    width: parent.width - 26
                    spacing: 2
                    Text {
                        text: model.entityId + "  " + model.typeLabel + "  \u00B7  " + model.severityLabel
                        color: Theme.mist; font.family: Theme.font; font.pixelSize: 12; font.weight: Font.DemiBold
                    }
                    Text {
                        width: parent.width; elide: Text.ElideRight
                        text: model.targetName + "  \u00B7  " + model.status + "  \u00B7  " + model.responders + " unit(s)  \u00B7  " + model.started
                        color: Theme.steel; font.family: Theme.font; font.pixelSize: 11
                    }
                }
                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        panel.selectedIncident = model.entityId
                        panel.controller.select(model.targetId)
                        panel.focusRequested(model.targetId)
                    }
                }
            }
            Text {
                visible: incidentList.count === 0
                anchors.centerIn: parent
                text: "No open incidents"
                color: Theme.steel; font.family: Theme.font; font.pixelSize: 12
            }
        }

        // Response for the chosen incident
        PanelTitle {
            visible: panel.selectedIncident !== ""
            text: "Response  \u00B7  " + panel.selectedIncident
            accent: Theme.orange
        }
        Text {
            visible: panel.selectedIncident !== "" && panel.candidateUnits.length === 0
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            text: panel.controller.historical ? "Read-only while viewing history."
                                              : "No suitable unit is available right now."
            color: Theme.steel; font.family: Theme.font; font.pixelSize: 11
        }
        Repeater {
            model: panel.candidateUnits
            delegate: RowLayout {
                required property var modelData
                Layout.fillWidth: true
                spacing: 6
                MapMarker { kind: "vehicle"; vehicleClass: modelData.vehicleClass; enabled: false; scale: 0.7
                            Layout.preferredWidth: 34; Layout.preferredHeight: 30 }
                Column {
                    Layout.fillWidth: true
                    Text { text: modelData.name; color: Theme.mist; font.family: Theme.font; font.pixelSize: 12; font.weight: Font.DemiBold }
                    Text { text: modelData.typeLabel + " \u00B7 " + modelData.role.toLowerCase() + " role"
                           color: modelData.role === "Primary" ? Theme.ok : Theme.steel; font.family: Theme.font; font.pixelSize: 10 }
                }
                DrButton {
                    text: "Dispatch"
                    style: "accent"
                    implicitHeight: 28
                    Layout.preferredWidth: 78
                    onClicked: panel.controller.dispatch(modelData.entityId, panel.selectedIncident)
                }
            }
        }
        DrButton {
            visible: panel.selectedIncident !== ""
            Layout.fillWidth: true
            text: "Resolve " + panel.selectedIncident
            enabled: !panel.controller.historical
            onClicked: panel.controller.resolve(panel.selectedIncident)
        }
    }
}
