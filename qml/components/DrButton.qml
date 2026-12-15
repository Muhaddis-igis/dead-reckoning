import QtQuick
import QtQuick.Controls.Basic
import DeadReckoning

// Flat command button. style: "primary" (orange), "accent" (cyan), "ghost".
Button {
    id: b
    property string style: "ghost"
    property bool checkedLook: false

    readonly property color base: style === "primary" ? Theme.orange : style === "accent" ? Theme.cyan : Theme.deepBlue

    implicitHeight: 34
    font.family: Theme.font
    font.pixelSize: 12
    font.weight: Font.DemiBold
    hoverEnabled: true

    contentItem: Text {
        text: b.text
        font: b.font
        color: !b.enabled ? Theme.steel
             : (b.style === "ghost" && !b.checkedLook ? Theme.mist : Theme.navy)
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
    background: Rectangle {
        radius: 6
        color: !b.enabled ? Qt.rgba(0.137, 0.235, 0.333, 0.35)
             : b.checkedLook ? Theme.cyan
             : b.style === "ghost" ? (b.down ? Qt.darker(Theme.deepBlue, 1.2) : b.hovered ? Qt.lighter(Theme.deepBlue, 1.25) : Qt.rgba(0.137, 0.235, 0.333, 0.75))
             : (b.down ? Qt.darker(b.base, 1.15) : b.hovered ? Qt.lighter(b.base, 1.1) : b.base)
        border.color: b.style === "ghost" ? Theme.line : "transparent"
    }
}
