import QtQuick
import QtQuick.Controls.Basic
import DeadReckoning

// Dark combo box. model: list of strings, or of objects with textRole/valueRole.
ComboBox {
    id: c
    implicitHeight: 30
    font.family: Theme.font
    font.pixelSize: 12

    contentItem: Text {
        leftPadding: 10
        rightPadding: 26
        text: c.displayText
        font: c.font
        color: c.enabled ? Theme.mist : Theme.steel
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
    indicator: Text {
        x: c.width - width - 10
        anchors.verticalCenter: parent.verticalCenter
        text: "\u25BE"
        color: Theme.cyan
        font.pixelSize: 12
    }
    background: Rectangle {
        radius: 6
        color: c.hovered ? Qt.lighter(Theme.panelSolid, 1.25) : Theme.panelSolid
        border.color: c.activeFocus ? Theme.cyan : Theme.line
    }
    delegate: ItemDelegate {
        id: d
        required property int index
        required property var modelData
        width: c.popup.width
        height: 28
        highlighted: c.highlightedIndex === index
        contentItem: Text {
            text: c.textRole ? (Array.isArray(c.model) ? d.modelData[c.textRole] : c.textAt(d.index)) : d.modelData
            color: c.currentIndex === d.index ? Theme.cyan : Theme.mist
            font: c.font
            elide: Text.ElideRight
            verticalAlignment: Text.AlignVCenter
        }
        background: Rectangle { color: d.highlighted ? Theme.deepBlue : "transparent" }
    }
    popup: Popup {
        y: c.height + 2
        width: c.width
        implicitHeight: Math.min(contentItem.implicitHeight + 8, 300)
        padding: 4
        contentItem: ListView {
            clip: true
            implicitHeight: contentHeight
            model: c.popup.visible ? c.delegateModel : null
            currentIndex: c.highlightedIndex
            ScrollIndicator.vertical: ScrollIndicator {}
        }
        background: Rectangle { radius: 6; color: Theme.panelSolid; border.color: Theme.cyan }
    }
}
