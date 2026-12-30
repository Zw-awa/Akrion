pragma Translator: "HelloPanel"
import QtQuick
import QtQuick.Controls as C
import QtQuick.Layouts
import Akrion.Ui as U

Item {
    required property var controller
    implicitHeight: 300
    ColumnLayout {
        anchors.centerIn: parent
        spacing: 16
        U.Icon {
            name: "grid"
            width: 36
            height: 36
            color: U.Theme.accent
            Layout.alignment: Qt.AlignHCenter
        }
        U.Label {
            text: "Hello, Akrion"
            font.pixelSize: 24
            font.bold: true
            Layout.alignment: Qt.AlignHCenter
        }
        U.Label {
            text: qsTr("An independent plugin in the workbench")
            color: U.Theme.muted
            Layout.alignment: Qt.AlignHCenter
        }
        U.Label {
            text: qsTr("This panel uses the public SDK and Akrion.Ui theme.")
            color: U.Theme.muted
            Layout.alignment: Qt.AlignHCenter
        }
    }
}
