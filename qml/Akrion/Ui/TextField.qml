import QtQuick
import QtQuick.Controls as C

C.TextField {
    id: root
    implicitHeight: Theme.controlHeight
    leftPadding: 10
    rightPadding: 10
    color: Theme.text
    placeholderTextColor: Theme.muted
    selectionColor: Theme.accent
    selectedTextColor: "white"
    font.family: Theme.fontFamily
    font.pixelSize: 12
    selectByMouse: true
    hoverEnabled: true
    opacity: enabled ? 1 : 0.48
    background: Rectangle {
        radius: Theme.radius
        color: Theme.canvas
        border.color: root.activeFocus ? Theme.accent : root.hovered ? Theme.muted : Theme.border
        border.width: root.activeFocus ? 2 : 1
    }
}
