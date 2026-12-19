import QtQuick
import QtQuick.Controls.Basic
import DeadReckoning

// Dark check box with a cyan tick.
CheckBox {
    id: c
    font.family: Theme.font
    font.pixelSize: 12
    spacing: 8
    padding: 2
    indicator: Rectangle {
        implicitWidth: 16
        implicitHeight: 16
        x: c.leftPadding
        y: (c.height - height) / 2
        radius: 4
        color: c.checked ? Theme.cyan : Theme.panelSolid
        border.color: c.checked ? Theme.cyan : Theme.steel
        Text {
            anchors.centerIn: parent
            visible: c.checked
            text: "\u2713"
            color: Theme.navy
            font.pixelSize: 12
            font.bold: true
        }
    }
    contentItem: Text {
        leftPadding: c.indicator.width + c.spacing
        text: c.text
        font: c.font
        color: c.enabled ? Theme.mist : Theme.steel
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
}
