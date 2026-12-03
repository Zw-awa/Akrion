import QtQuick
import QtQuick.Controls as C

C.Label {
    color: Theme.text
    font.family: Theme.fontFamily
    font.pixelSize: 12
    opacity: enabled ? 1 : 0.48
}
