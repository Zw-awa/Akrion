import QtQuick
import QtQuick.Controls as C

C.ComboBox {
    id: root
    // Translate display labels separately so changing languages preserves the selected value.
    property var labels: []
    displayText: labels[currentIndex] ?? currentText
    implicitHeight: Theme.controlHeight
    implicitWidth: 140
    leftPadding: 10
    rightPadding: 28
    font.family: Theme.fontFamily
    font.pixelSize: 12
    hoverEnabled: true
    opacity: enabled ? 1 : 0.48
    contentItem: Label {
        text: root.displayText
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
    indicator: Icon {
        name: "chevron"
        rotation: 90
        width: 14
        height: 14
        x: root.width - width - 8
        y: (root.height - height) / 2
        color: Theme.muted
    }
    background: Rectangle {
        radius: Theme.radius
        color: root.hovered ? Theme.hover : Theme.surface
        border.color: root.activeFocus ? Theme.accent : Theme.border
        border.width: root.activeFocus ? 2 : 1
    }
    delegate: C.ItemDelegate {
        width: root.width
        height: 32
        highlighted: root.highlightedIndex === index
        contentItem: Label {
            text: root.labels[index] ?? (root.textRole ? model[root.textRole] : modelData)
            elide: Text.ElideRight
            verticalAlignment: Text.AlignVCenter
        }
        background: Rectangle {
            color: parent.highlighted ? Theme.selected : Theme.surface
        }
    }
    popup: C.Popup {
        y: root.height + 4
        width: root.width
        padding: 4
        implicitHeight: Math.min(contentItem.implicitHeight + 8, 280)
        contentItem: ListView {
            clip: true
            implicitHeight: contentHeight
            model: root.popup.visible ? root.delegateModel : null
            currentIndex: root.highlightedIndex
            C.ScrollBar.vertical: ScrollBar {}
        }
        background: Rectangle {
            color: Theme.surface
            border.color: Theme.border
            radius: 4
        }
    }
}
