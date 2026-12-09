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
            text: "独立插件，也能拥有完整的工作台。"
            color: U.Theme.muted
            Layout.alignment: Qt.AlignHCenter
        }
        U.Label {
            text: "此面板使用公开 SDK 与 Akrion.Ui 主题。"
            color: U.Theme.muted
            Layout.alignment: Qt.AlignHCenter
        }
    }
}
