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
            text: "探索信号"
            font.pixelSize: 18
            font.bold: true
        }
        U.Label {
            text: "无需设备，用可复现的信号试一试。"
            wrapMode: Text.Wrap
            Layout.fillWidth: true
            color: U.Theme.muted
            Layout.bottomMargin: 14
        }
        U.Label {
            text: "输入信号"
        }
        U.ComboBox {
            id: input
            Layout.fillWidth: true
            model: ["step", "sine", "sweep", "constant"]
            enabled: !controller.running
        }
        U.Label {
            text: "噪声"
            Layout.topMargin: 6
        }
        U.ComboBox {
            id: noise
            Layout.fillWidth: true
            model: ["gaussian", "uniform", "none"]
            enabled: !controller.running
        }
        U.Label {
            text: "算法"
            Layout.topMargin: 6
        }
        U.ComboBox {
            id: algorithm
            Layout.fillWidth: true
            model: ["p_control", "pid", "passthrough", "median_filter", "disabled"]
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
        U.Button {
            text: controller.running ? "停止演示" : "开始演示"
            glyph: "play"
            primary: !controller.running
            Layout.fillWidth: true
            Layout.topMargin: 14
            enabled: controller.running || decoder.count > 0
            onClicked: controller.running ? controller.stop() : controller.start({
                input: input.currentText,
                noise: noise.currentText,
                algorithm: algorithm.currentText
            }, decoder.currentText)
        }
        U.Label {
            text: controller.running ? "● 演示运行中" : "○ 等待开始"
            color: controller.running ? U.Theme.success : U.Theme.muted
            Layout.topMargin: 8
        }
        U.Label {
            text: controller.message
            visible: text.length > 0
            wrapMode: Text.Wrap
            Layout.fillWidth: true
            color: U.Theme.muted
            font.pixelSize: 11
        }
    }
}
