import QtQuick
import DeadReckoning

// Translucent navy panel floating over the city, with a thin cyan accent.
Rectangle {
    id: p
    property color accent: Theme.cyan
    default property alias content: inner.data
    property alias padding: inner.anchors.margins

    color: Theme.panel
    radius: 10
    border.color: Theme.line
    border.width: 1

    Rectangle {
        anchors.top: parent.top
        anchors.horizontalCenter: parent.horizontalCenter
        width: parent.width - 2 * parent.radius
        height: 2
        color: p.accent
        opacity: 0.85
    }
    // Swallow clicks so they do not reach the 3D view underneath.
    MouseArea { anchors.fill: parent; acceptedButtons: Qt.AllButtons; onWheel: (w) => w.accepted = true }

    Item {
        id: inner
        anchors.fill: parent
        anchors.margins: 14
    }
}
