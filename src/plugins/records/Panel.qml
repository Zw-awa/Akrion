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
            text: "保留这次发现"
            font.pixelSize: 18
            font.bold: true
        }
        U.Label {
            text: "记录完整数据，随后回放和分析。"
            color: U.Theme.muted
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            Layout.bottomMargin: 14
        }
        U.Label {
            text: "记录名称"
        }
        U.TextField {
            id: name
            placeholderText: "为这次记录命名"
            Layout.fillWidth: true
            enabled: !controller.recording
        }
        U.Button {
            text: controller.recording ? "保存并停止" : "开始记录"
            glyph: "record"
            primary: !controller.recording
            Layout.fillWidth: true
            onClicked: controller.recording ? controller.stopRecording() : controller.startRecording(name.text)
        }
        U.Label {
            text: controller.recording ? "● 正在录制" : "请先连接设备或启动演示"
            color: controller.recording ? U.Theme.error : U.Theme.muted
            wrapMode: Text.Wrap
            Layout.fillWidth: true
            font.pixelSize: 11
        }
        U.Divider {
            Layout.fillWidth: true
            Layout.topMargin: 18
            Layout.bottomMargin: 12
        }
        RowLayout {
            Layout.fillWidth: true
            U.Label {
                text: "已有记录"
                font.bold: true
                Layout.fillWidth: true
            }
            U.Button {
                text: "刷新"
                flat: true
                onClicked: controller.refresh()
            }
        }
        U.ComboBox {
            id: history
            model: controller.history
            textRole: "name"
            valueRole: "id"
            Layout.fillWidth: true
        }
        U.Button {
            text: "回放记录"
            glyph: "play"
            Layout.fillWidth: true
            enabled: history.count > 0 && !controller.recording
            onClicked: controller.replay(history.currentValue)
        }
        U.Label {
            text: history.count ? "回放会替换当前波形视图。" : "还没有记录。"
            color: U.Theme.muted
            font.pixelSize: 11
        }
        U.Label {
            text: controller.message
            visible: text.length > 0
            wrapMode: Text.Wrap
            Layout.fillWidth: true
            color: U.Theme.muted
            Layout.topMargin: 12
            font.pixelSize: 11
        }
    }
}
