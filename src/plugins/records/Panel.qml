pragma Translator: "RecordsPanel"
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
            text: qsTr("Record a session")
            font.pixelSize: 18
            font.bold: true
        }
        U.Label {
            text: qsTr("Save the full signal for replay and analysis.")
            color: U.Theme.muted
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            Layout.bottomMargin: 14
        }
        U.Label {
            text: qsTr("Recording name")
        }
        U.TextField {
            id: name
            placeholderText: qsTr("Name this recording")
            Layout.fillWidth: true
            enabled: !controller.recording
        }
        U.Button {
            text: controller.recording ? qsTr("Save and stop") : qsTr("Start recording")
            glyph: "record"
            primary: !controller.recording
            Layout.fillWidth: true
            onClicked: controller.recording ? controller.stopRecording() : controller.startRecording(name.text)
        }
        U.Label {
            text: controller.recording ? qsTr("● Recording") : qsTr("Connect a device or start a demo first")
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
                text: qsTr("Recordings")
                font.bold: true
                Layout.fillWidth: true
            }
            U.Button {
                text: qsTr("Refresh")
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
            text: qsTr("Replay")
            glyph: "play"
            Layout.fillWidth: true
            enabled: history.count > 0 && !controller.recording
            onClicked: controller.replay(history.currentValue)
        }
        U.Label {
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            text: history.count ? qsTr("Replay replaces the current waveform.") : qsTr("No recordings yet.")
            color: U.Theme.muted
            font.pixelSize: 11
        }
        U.Label {
            text: {
                const message = qsTranslate("Status", controller.message);
                return message.includes("%1") ? message.arg(controller.messageArgument) : message;
            }
            visible: text.length > 0
            wrapMode: Text.Wrap
            Layout.fillWidth: true
            color: U.Theme.muted
            Layout.topMargin: 12
            font.pixelSize: 11
        }
    }
}
