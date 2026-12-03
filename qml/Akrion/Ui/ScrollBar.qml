import QtQuick
import QtQuick.Controls as C

C.ScrollBar {
    id: root
    padding: 2
    implicitWidth: 12
    implicitHeight: 12
    contentItem: Rectangle {
        implicitWidth: 8
        implicitHeight: 8
        radius: 4
        color: root.pressed ? Theme.accent : Theme.muted
        opacity: root.size >= 1 ? 0 : root.hovered || root.pressed ? 0.7 : 0.3
    }
}
