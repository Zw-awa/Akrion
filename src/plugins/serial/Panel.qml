pragma Translator: "SerialPanel"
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
            text: qsTr("Connect device")
            font.pixelSize: 18
            font.bold: true
        }
        U.Label {
            text: qsTr("Select a port and decoder to start receiving data.")
            color: U.Theme.muted
            wrapMode: Text.Wrap
            Layout.fillWidth: true
            Layout.bottomMargin: 14
        }
        U.Label {
            text: qsTr("Serial port")
        }
        U.TextField {
            id: port
            Layout.fillWidth: true
            placeholderText: qsTr("COM3 or /dev/ttyUSB0")
            enabled: !controller.running
            Accessible.name: qsTr("Port name")
        }
        U.Label {
            text: qsTr("Baud rate")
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
            text: qsTr("Decoder")
            Layout.topMargin: 6
        }
        U.ComboBox {
            id: decoder
            Layout.fillWidth: true
            model: controller.decoders
            enabled: !controller.running
        }
        U.Label {
            text: decoder.count ? qsTr("8 data bits · No parity · 1 stop bit") : qsTr("Install a decoder plugin first")
            color: decoder.count ? U.Theme.muted : U.Theme.warning
            wrapMode: Text.Wrap
            Layout.fillWidth: true
            font.pixelSize: 11
        }
        U.Button {
            text: controller.running ? qsTr("Disconnect") : qsTr("Connect device")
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
            text: controller.running ? qsTr("● Connected") : qsTr("○ Disconnected")
            color: controller.running ? U.Theme.success : U.Theme.muted
        }
        U.Label {
            text: qsTranslate("Status", controller.message)
            visible: text.length > 0
            wrapMode: Text.Wrap
            Layout.fillWidth: true
            color: U.Theme.muted
            font.pixelSize: 11
        }
        U.Label {
            text: qsTr("Save data in Record and replay. Capture continues when the sidebar is collapsed.")
            wrapMode: Text.Wrap
            Layout.fillWidth: true
            color: U.Theme.muted
            Layout.topMargin: 14
            font.pixelSize: 11
        }
    }
}
