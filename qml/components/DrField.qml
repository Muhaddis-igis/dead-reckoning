import QtQuick
import QtQuick.Controls.Basic
import DeadReckoning

// Dark single-line text field.
TextField {
    id: f
    implicitHeight: 30
    font.family: Theme.mono
    font.pixelSize: 12
    color: enabled ? Theme.mist : Theme.steel
    placeholderTextColor: Theme.steel
    selectionColor: Theme.cyan
    selectedTextColor: Theme.navy
    leftPadding: 10
    background: Rectangle {
        radius: 6
        color: Theme.panelSolid
        border.color: f.activeFocus ? Theme.cyan : (f.acceptableInput ? Theme.line : Theme.danger)
    }
}
