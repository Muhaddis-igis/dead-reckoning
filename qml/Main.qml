import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Dialogs
import DeadReckoning

// Main window: the 3D city fills the window; translucent panels float on top.
ApplicationWindow {
    id: win

    required property SimulationController controller
    property alias scene: scene
    // false hides all panels (used by --capture for a scene-only render)
    property bool chrome: true

    width: 1600
    height: 960
    minimumWidth: 1280
    minimumHeight: 760
    visible: true
    color: Theme.navy
    title: "DEAD RECKONING - Urban Incident Simulation and Reconstruction"
    font.family: Theme.font

    CityScene {
        id: scene
        anchors.fill: parent
        controller: win.controller
        // Map markers are only drawn in the open part of the view between the panels.
        markerArea: !win.chrome ? Qt.rect(0, 0, width, height)
                    : Qt.rect(incidentPanel.x + incidentPanel.width, topBar.y + topBar.height,
                              entityPanel.x - incidentPanel.x - incidentPanel.width,
                              historyPanel.y - topBar.y - topBar.height)
    }

    // Warm tint over the desaturated city while viewing history.
    Rectangle {
        anchors.fill: scene
        color: Theme.orange
        opacity: win.controller.historical ? 0.07 : 0
        Behavior on opacity { NumberAnimation { duration: 250 } }
    }

    readonly property int gap: 12

    TopBar {
        id: topBar
        visible: win.chrome
        controller: win.controller
        anchors { left: parent.left; right: parent.right; top: parent.top; margins: win.gap }
        onNewRequested: win.controller.newScenario()
        onImportRequested: mapDialog.open()
        onOpenRequested: openDialog.open()
        onSaveRequested: saveDialog.open()
        onOverviewRequested: scene.rig.reset()
    }

    IncidentPanel {
        id: incidentPanel
        visible: win.chrome
        controller: win.controller
        width: 318
        anchors { left: parent.left; top: topBar.bottom; bottom: historyPanel.top; margins: win.gap }
        onFocusRequested: (id) => scene.focusOn(id)
    }

    EntityPanel {
        id: entityPanel
        visible: win.chrome
        controller: win.controller
        width: 300
        anchors { right: parent.right; top: topBar.bottom; bottom: historyPanel.top; margins: win.gap }
        onFocusRequested: (id) => scene.focusOn(id)
    }

    HistoryPanel {
        id: historyPanel
        visible: win.chrome
        controller: win.controller
        height: 212
        anchors { left: parent.left; right: parent.right; bottom: parent.bottom; margins: win.gap }
    }

    // Historical mode frame around the city view
    Rectangle {
        anchors.fill: parent
        color: "transparent"
        border.color: Theme.orange
        border.width: 3
        visible: win.controller.historical
    }

    Toast {
        id: toast
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.top: topBar.bottom
        anchors.topMargin: 14
    }
    Connections {
        target: win.controller
        function onErrorOccurred(message) { toast.show(message, true) }
        function onNotice(message) { toast.show(message, false) }
    }

    FileDialog {
        id: openDialog
        title: "Load scenario"
        nameFilters: ["DEAD RECKONING scenario (*.json)", "All files (*)"]
        onAccepted: win.controller.loadScenario(selectedFile)
    }
    FileDialog {
        id: mapDialog
        title: "Open a GeoPackage with buildings and roads"
        nameFilters: ["GeoPackage (*.gpkg)", "All files (*)"]
        onAccepted: importDialog.openFile(selectedFile)
    }
    ImportDialog {
        id: importDialog
        objectName: "importDialog"
        controller: win.controller
    }
    FileDialog {
        id: saveDialog
        title: "Save scenario"
        fileMode: FileDialog.SaveFile
        defaultSuffix: "json"
        nameFilters: ["DEAD RECKONING scenario (*.json)"]
        onAccepted: win.controller.saveScenario(selectedFile)
    }

    Component.onCompleted: scene.forceActiveFocus()
}
