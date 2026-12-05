import QtQuick
import QtQuick.Controls as C
import QtQuick.Layouts
import Akrion.Ui as U

Item {
    required property var controller
    implicitHeight: form.implicitHeight + 32
    ColumnLayout {
        id: form
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 16
        spacing: 10
        U.Label {
            text: "连接设备"
            font.pixelSize: 18
            font.bold: true
        }
        U.Label {
            text: "选择串口和协议，开始接收数据。"
            color: U.Theme.muted
            wrapMode: Text.Wrap
            Layout.fillWidth: true
            Layout.bottomMargin: 14
        }
        U.Label {
            text: "串口"
        }
        U.TextField {
            id: port
            Layout.fillWidth: true
            placeholderText: "COM3 或 /dev/ttyUSB0"
            enabled: !controller.running
            Accessible.name: "串口名称"
        }
        U.Label {
            text: "波特率"
            Layout.topMargin: 6
        }
        U.ComboBox {
            id: baud
            Layout.fillWidth: true
            model: ["9600", "19200", "38400", "57600", "115200", "230400", "460800", "921600"]
            currentIndex: 4
            enabled: !controller.running
        }
        U.Label {
            text: "协议解析器"
            Layout.topMargin: 6
        }
        U.ComboBox {
            id: decoder
            Layout.fillWidth: true
            model: controller.decoders
            enabled: !controller.running
        }
        U.Label {
            text: decoder.count ? "8 数据位 · 无校验 · 1 停止位" : "请先安装一个协议解析插件"
            color: decoder.count ? U.Theme.muted : U.Theme.warning
            wrapMode: Text.Wrap
            Layout.fillWidth: true
            font.pixelSize: 11
        }
        U.Button {
            text: controller.running ? "断开连接" : "连接设备"
            glyph: "plug"
            primary: !controller.running
            Layout.fillWidth: true
            Layout.topMargin: 14
            enabled: controller.running || (port.text.trim().length > 0 && decoder.count > 0)
            onClicked: controller.running ? controller.stop() : controller.start({
                port: port.text,
                baud: Number(baud.currentText)
            }, decoder.currentText)
        }
        U.Divider {
            Layout.fillWidth: true
            Layout.topMargin: 14
            Layout.bottomMargin: 6
        }
        U.Label {
            text: controller.running ? "● 已连接" : "○ 未连接"
            color: controller.running ? U.Theme.success : U.Theme.muted
        }
        U.Label {
            text: controller.message
            visible: text.length > 0
            wrapMode: Text.Wrap
            Layout.fillWidth: true
            color: U.Theme.muted
            font.pixelSize: 11
        }
        U.Label {
            text: "采集启动后，可在「记录与回放」中保存数据。收起工具栏不会中断采集。"
            wrapMode: Text.Wrap
            Layout.fillWidth: true
            color: U.Theme.muted
            Layout.topMargin: 14
            font.pixelSize: 11
        }
    }
}
