import QtQuick
import QtQuick.Controls as C

C.Button {
    id: control
    property string glyph: "close"
    property bool destructive: false
    implicitWidth: 46
    implicitHeight: 44
    hoverEnabled: true
    Accessible.name: text
    background: Rectangle {
        color: control.down ? (control.destructive ? "#B91C1C" : Theme.selected) : control.hovered ? (control.destructive ? "#C42B36" : Theme.hover) : "transparent"
        border.color: control.activeFocus ? Theme.accent : "transparent"
        border.width: 2
    }
    contentItem: Item {
        Icon {
            anchors.centerIn: parent
            name: control.glyph
            color: control.destructive && (control.hovered || control.down) ? "white" : Theme.text
            width: 18
            height: 18
        }
    }
    C.ToolTip {
        visible: control.hovered
        delay: 700
        text: control.text
        contentItem: Label {
            text: control.text
        }
        background: Rectangle {
            color: Theme.surface
            border.color: Theme.border
            radius: Theme.radius
        }
    }
}
