import QtQuick
import DeadReckoning

// Short message at the top of the city view (errors in red, notices in cyan).
Rectangle {
    id: t
    property bool error: false
    function show(message, isError) {
        label.text = message
        error = isError
        opacity = 1
        hide.restart()
    }

    width: Math.min(620, label.implicitWidth + 48)
    height: 40
    radius: 8
    color: Theme.panelSolid
    border.color: error ? Theme.danger : Theme.cyan
    border.width: 1
    opacity: 0
    visible: opacity > 0
    Behavior on opacity { NumberAnimation { duration: 220 } }

    Rectangle { width: 4; height: parent.height - 16; radius: 2; x: 10; anchors.verticalCenter: parent.verticalCenter
                color: t.error ? Theme.danger : Theme.cyan }
    Text {
        id: label
        x: 24
        width: parent.width - 34
        anchors.verticalCenter: parent.verticalCenter
        color: Theme.mist
        font.family: Theme.font
        font.pixelSize: 13
        elide: Text.ElideRight
    }
    Timer { id: hide; interval: 4200; onTriggered: t.opacity = 0 }
}
