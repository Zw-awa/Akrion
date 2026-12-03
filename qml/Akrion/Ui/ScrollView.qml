import QtQuick.Controls as C

C.ScrollView {
    id: root
    clip: true
    C.ScrollBar.vertical: ScrollBar {
        x: root.width-width
        y: root.topPadding
        height: root.availableHeight
        visible: size<1
    }
    C.ScrollBar.horizontal: ScrollBar {
        x: root.leftPadding
        y: root.height-height
        width: root.availableWidth
        visible: size<1
    }
}
