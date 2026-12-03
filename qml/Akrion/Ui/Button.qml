import QtQuick
import QtQuick.Controls as C

C.Button {
    id: root
    property bool primary: false
    property string glyph: ""
    property string hint: ""
    implicitHeight: Theme.controlHeight
    implicitWidth: Math.max(32, label.implicitWidth + (glyph ? 28 : 0) + 24)
    padding: 10
    hoverEnabled: true
    font.family: Theme.fontFamily
    font.pixelSize: 12
    opacity: enabled ? 1 : 0.42
    Accessible.name: text || hint
    background: Rectangle {
        radius: Theme.radius
        color: root.primary ? (root.down ? Theme.accentPressed : root.hovered ? Theme.accentHover : Theme.accent) : root.down || root.checked ? Theme.selected : root.hovered ? Theme.hover : root.flat ? "transparent" : Theme.surface
        border.width: root.activeFocus ? 2 : 1
        border.color: root.activeFocus ? Theme.accent : root.primary || root.flat ? "transparent" : Theme.border
    }
    contentItem: Item {
        Icon {
            id: icon
            visible: root.glyph !== ""
            name: root.glyph
            color: root.primary ? "white" : root.checked ? Theme.accent : Theme.text
            anchors.verticalCenter: parent.verticalCenter
            x: root.text ? 0 : (parent.width - width) / 2
        }
        Label {
            id: label
            anchors.verticalCenter: parent.verticalCenter
            x: root.glyph ? 28 : 0
            width: parent.width - x
            text: root.text
            color: root.primary ? "white" : root.checked ? Theme.accent : Theme.text
            horizontalAlignment: Text.AlignHCenter
            elide: Text.ElideRight
        }
    }
    C.ToolTip {
        visible: root.hovered && root.hint !== ""
        delay: 600
        text: root.hint
        contentItem: Label {
            text: root.hint
            wrapMode: Text.Wrap
        }
        background: Rectangle {
            color: Theme.surface
            border.color: Theme.border
            radius: Theme.radius
        }
    }
}
