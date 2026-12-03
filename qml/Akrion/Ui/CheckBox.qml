import QtQuick
import QtQuick.Controls as C

C.CheckBox {
    id: root
    implicitHeight: 30
    spacing: 8
    padding: 2
    hoverEnabled: true
    font.family: Theme.fontFamily
    font.pixelSize: 12
    opacity: enabled ? 1 : 0.48
    indicator: Rectangle {
        implicitWidth: 16
        implicitHeight: 16
        x: root.leftPadding
        y: (root.height - height) / 2
        radius: 3
        color: root.down ? Theme.accentPressed : root.checked ? Theme.accent : root.hovered ? Theme.hover : Theme.canvas
        border.color: root.activeFocus ? Theme.accent : root.checked ? Theme.accent : Theme.muted
        border.width: root.activeFocus ? 2 : 1
        Label {
            anchors.centerIn: parent
            text: "✓"
            visible: root.checked
            color: "white"
            font.pixelSize: 12
        }
    }
    contentItem: Label {
        text: root.text
        leftPadding: root.indicator.width + root.spacing
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
}
