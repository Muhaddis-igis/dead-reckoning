import QtQuick
import DeadReckoning

// Small uppercase section heading with an accent tick.
Item {
    id: t
    property string text
    property color accent: Theme.cyan
    implicitHeight: 20
    implicitWidth: label.implicitWidth + 14

    Rectangle { width: 3; height: 12; radius: 1.5; color: t.accent; anchors.verticalCenter: parent.verticalCenter }
    Text {
        id: label
        x: 10
        anchors.verticalCenter: parent.verticalCenter
        text: t.text.toUpperCase()
        color: Theme.steel
        font.family: Theme.font
        font.pixelSize: 11
        font.weight: Font.DemiBold
        font.letterSpacing: 1.4
    }
}
