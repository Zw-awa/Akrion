pragma Translator: "AlgorithmsPanel"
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
            text: qsTr("Explore signals")
            font.pixelSize: 18
            font.bold: true
        }
        U.Label {
            text: qsTr("Try a repeatable signal without a device.")
            wrapMode: Text.Wrap
            Layout.fillWidth: true
            color: U.Theme.muted
            Layout.bottomMargin: 14
        }
        U.Label {
            text: qsTr("Input signal")
        }
        U.ComboBox {
            id: input
            labels: [qsTr("Step"), qsTr("Sine"), qsTr("Sweep"), qsTr("Constant")]
            Layout.fillWidth: true
            model: ["step", "sine", "sweep", "constant"]
            enabled: !controller.running
        }
        U.Label {
            text: qsTr("Noise")
            Layout.topMargin: 6
        }
        U.ComboBox {
            id: noise
            labels: [qsTr("Gaussian"), qsTr("Uniform"), qsTr("None")]
            Layout.fillWidth: true
            model: ["gaussian", "uniform", "none"]
            enabled: !controller.running
        }
        U.Label {
            text: qsTr("Algorithm")
            Layout.topMargin: 6
        }
        U.ComboBox {
            id: algorithm
            labels: [qsTr("Proportional control"), "PID", qsTr("Pass-through"), qsTr("Median filter"), qsTr("Disabled")]
            Layout.fillWidth: true
            model: ["p_control", "pid", "passthrough", "median_filter", "disabled"]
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
        U.Button {
            objectName: "demoToggle"
            text: controller.running ? qsTr("Stop demo") : qsTr("Start demo")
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
            text: controller.running ? qsTr("● Demo running") : qsTr("○ Ready to start")
            color: controller.running ? U.Theme.success : U.Theme.muted
            Layout.topMargin: 8
        }
        U.Label {
            text: qsTranslate("Status", controller.message)
            visible: text.length > 0
            wrapMode: Text.Wrap
            Layout.fillWidth: true
            color: U.Theme.muted
            font.pixelSize: 11
        }
    }
}
