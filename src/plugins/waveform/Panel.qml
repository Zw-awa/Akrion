pragma Translator: "WaveformPanel"
import QtQuick
import QtQuick.Controls as C
import QtQuick.Layouts
import Akrion.Ui as U
import Akrion 1.0

Item {
    id: root
    implicitHeight: 530

    required property var controller
    readonly property string layoutKey: "akrion.waveform/plot/"
    property bool channelsOpen: U.Theme.value(layoutKey + "channelsOpen", true)
    property bool narrow: width < 820
    property bool inspectorExpanded: false
    function toggleChannels() {
        U.Preferences.setValue(layoutKey + "channelsOpen", !channelsOpen);
    }
    function groupName(label) {
        return label === "No unit" ? qsTr("No unit") : label;
    }
    property var activeGroups: controller ? controller.groupInfo.filter(function (group) {
        return group.visibleChannels > 0;
    }) : []
    property var timeTickModel: {
        if (!controller)
            return [];
        controller.viewStartUs;
        controller.viewEndUs;
        const plotWidth = Math.max(1, waveformView.width - waveformView.leftInset - waveformView.rightInset);
        const tickSpacing = controller.timeAxis === "host" ? 150 : 90;
        const maximumTicks = Math.max(2, Math.min(10, Math.floor(plotWidth / tickSpacing) + 1));
        return controller.timeTicks(maximumTicks);
    }

    function timeText(timeUs) {
        if (!controller)
            return "--";
        if (controller.timeAxis === "host")
            return Qt.formatTime(new Date(Number(timeUs) / 1000), "HH:mm:ss.zzz");
        const spanSeconds = Math.abs(Number(controller.viewEndUs - controller.viewStartUs)) / 1000000;
        const decimals = spanSeconds >= 20 ? 0 : spanSeconds >= 2 ? 1 : spanSeconds >= 0.2 ? 2 : spanSeconds >= 0.02 ? 3 : spanSeconds >= 0.002 ? 4 : 6;
        return (Number(timeUs) / 1000000).toFixed(decimals) + " s";
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 44
            color: U.Theme.canvas
            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 16
                anchors.rightMargin: 12
                spacing: 6
                U.Icon {
                    name: "wave"
                    color: U.Theme.accent
                }
                U.Label {
                    text: qsTr("Waveform")
                    font.bold: true
                    visible: root.width > 650
                }
                U.Label {
                    text: controller.paused ? qsTr("Paused") : controller.totalFrames ? qsTr("Live") : qsTr("Waiting for data")
                    color: U.Theme.muted
                    visible: root.width > 790
                }
                Item {
                    Layout.fillWidth: true
                }
                U.ComboBox {
                    id: axis
                    implicitWidth: 120
                    visible: root.width > 600
                    model: ["device", "host"]
                    labels: [qsTr("Device time"), qsTr("Host time")]
                    currentIndex: controller.timeAxis === "host" ? 1 : 0
                    onActivated: controller.timeAxis = currentIndex ? "host" : "device"
                }
                U.ComboBox {
                    id: windowSelector
                    implicitWidth: 76
                    model: ["1 s", "5 s", "10 s", "30 s", "60 s"]
                    currentIndex: [1, 5, 10, 30, 60].indexOf(controller.windowSeconds)
                    displayText: controller.windowSeconds + " s"
                    onActivated: controller.windowSeconds = [1, 5, 10, 30, 60][currentIndex]
                }
                U.Button {
                    text: controller.paused ? qsTr("Resume") : qsTr("Pause")
                    flat: true
                    checked: controller.paused
                    onClicked: controller.paused = !controller.paused
                    hint: qsTr("Pause the display while capture continues")
                }
                U.Button {
                    text: qsTr("Follow")
                    flat: true
                    visible: root.width > 500
                    onClicked: {
                        controller.follow = true;
                        controller.paused = false;
                    }
                }
                U.Button {
                    text: qsTr("Fit Y")
                    flat: true
                    visible: root.width > 660
                    onClicked: root.activeGroups.forEach(g => controller.resetGroupRange(g.key))
                }
                U.Button {
                    glyph: "settings"
                    flat: true
                    hint: qsTr("Waveform settings")
                    onClicked: plotSettings.open()
                }
                U.Button {
                    glyph: "sidebar"
                    flat: true
                    hint: qsTr("Toggle channels")
                    checked: channelPane.visible || channelDrawer.opened
                    onClicked: root.narrow ? channelDrawer.open() : root.toggleChannels()
                }
            }
            U.Divider {
                width: parent.width
                anchors.bottom: parent.bottom
            }
        }
        C.SplitView {
            id: plotSplit
            Layout.fillWidth: true
            Layout.fillHeight: true
            onResizingChanged: if (!resizing && channelPane.visible)
                U.Preferences.setValue(root.layoutKey + "channelWidth", channelPane.width)
            handle: Rectangle {
                implicitWidth: 4
                color: C.SplitHandle.pressed ? U.Theme.accent : U.Theme.border
            }
            Item {
                id: plotHost
                C.SplitView.fillWidth: true
                C.SplitView.minimumWidth: 200
                clip: true

                Rectangle {
                    anchors.fill: parent
                    color: U.Theme.canvas
                }

                WaveformView {
                    id: waveformView
                    anchors.fill: parent
                    controller: root.controller
                    colors: U.Theme.plotColors
                }

                Repeater {
                    model: root.activeGroups
                    delegate: Item {
                        required property int index
                        required property var modelData

                        x: 4
                        y: waveformView.topInset + index * groupSlotHeight
                        width: waveformView.leftInset - 10
                        height: groupSlotHeight - 8
                        property real groupSlotHeight: (waveformView.height - waveformView.topInset - waveformView.bottomInset + 8) / Math.max(1, root.activeGroups.length)
                        property var tickModel: root.controller.valueTicks(Number(modelData.minimum), Number(modelData.maximum), 6)

                        Repeater {
                            model: parent.tickModel
                            delegate: U.Label {
                                required property var modelData
                                x: 0
                                y: Number(modelData.position) * parent.height - height / 2
                                width: parent.width
                                text: modelData.label
                                horizontalAlignment: Text.AlignRight
                                color: U.Theme.muted
                                font.family: U.Theme.mono
                                font.pixelSize: 10
                            }
                        }

                        U.Label {
                            x: parent.width + 12
                            y: 4
                            text: modelData.unit ? modelData.label + " [" + modelData.unit + "]" : root.groupName(modelData.label)
                            color: U.Theme.muted
                            font.pixelSize: 10
                        }

                        MouseArea {
                            anchors.fill: parent
                            acceptedButtons: Qt.LeftButton
                            cursorShape: Qt.SizeVerCursor
                            preventStealing: true
                            property real previousY: 0

                            onPressed: function (mouse) {
                                previousY = mouse.y;
                            }
                            onPositionChanged: function (mouse) {
                                if (!pressed || height <= 0)
                                    return;
                                const delta = mouse.y - previousY;
                                previousY = mouse.y;
                                if (delta !== 0)
                                    root.controller.panGroupBy(modelData.key, delta / height);
                            }
                            onWheel: function (wheel) {
                                const steps = wheel.angleDelta.y / 120;
                                if (steps !== 0)
                                    root.controller.zoomGroupAt(modelData.key, Math.max(0, Math.min(1, wheel.y / height)), Math.pow(1.25, steps));
                                wheel.accepted = true;
                            }
                            onDoubleClicked: function (mouse) {
                                root.controller.resetGroupRange(modelData.key);
                                mouse.accepted = true;
                            }
                        }
                    }
                }

                Repeater {
                    model: root.timeTickModel
                    delegate: U.Label {
                        required property var modelData
                        x: Math.max(waveformView.leftInset, Math.min(waveformView.width - waveformView.rightInset - width, waveformView.leftInset + (waveformView.width - waveformView.leftInset - waveformView.rightInset) * Number(modelData.position) - width / 2))
                        y: waveformView.height - waveformView.bottomInset + 4
                        text: root.timeText(modelData.timeUs)
                        color: U.Theme.muted
                        font.family: U.Theme.mono
                        font.pixelSize: 10
                    }
                }

                Rectangle {
                    id: cursorPopup
                    visible: controller.cursorVisible && controller.cursorValues.length > 0
                    x: Math.max(8, Math.min(plotHost.width - width - 8, waveformView.leftInset + controller.cursorPosition * (waveformView.width - waveformView.leftInset - waveformView.rightInset) + 10))
                    y: 16
                    width: Math.min(224, plotHost.width - 16)
                    height: cursorColumn.implicitHeight + 16
                    color: U.Theme.canvas
                    border.color: U.Theme.border
                    radius: 4

                    ColumnLayout {
                        id: cursorColumn
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.top: parent.top
                        anchors.margins: 8
                        spacing: 3

                        U.Label {
                            Layout.fillWidth: true
                            text: controller.cursorTimeLabel + (controller.cursorSnapLabel ? " · " + qsTranslate("WaveformPanel", controller.cursorSnapLabel) : "")
                            elide: Text.ElideRight
                            color: U.Theme.muted
                            font.pixelSize: 10
                        }
                        Repeater {
                            model: controller.cursorValues
                            delegate: RowLayout {
                                required property var modelData
                                Layout.fillWidth: true
                                spacing: 6

                                Rectangle {
                                    implicitWidth: 8
                                    implicitHeight: 8
                                    color: modelData.color
                                }
                                U.Label {
                                    text: modelData.label
                                    elide: Text.ElideRight
                                    Layout.fillWidth: true
                                    font.pixelSize: 10
                                }
                                U.Label {
                                    text: Number(modelData.value).toPrecision(7) + (modelData.unit ? " " + modelData.unit : "")
                                    font.family: U.Theme.mono
                                    font.pixelSize: 10
                                }
                            }
                        }
                    }
                }

                Column {
                    anchors.centerIn: parent
                    width: Math.max(0, parent.width - 32)
                    visible: controller.totalFrames === 0
                    spacing: 4

                    U.Label {
                        anchors.horizontalCenter: parent.horizontalCenter
                        width: parent.width
                        wrapMode: Text.Wrap
                        horizontalAlignment: Text.AlignHCenter
                        text: qsTr("Ready for a signal")
                        font.bold: true
                        color: U.Theme.text
                    }
                    U.Label {
                        anchors.horizontalCenter: parent.horizontalCenter
                        width: parent.width
                        wrapMode: Text.Wrap
                        horizontalAlignment: Text.AlignHCenter
                        text: qsTr("Connect a device, start a demo or replay a recording")
                        color: U.Theme.muted
                        font.pixelSize: 11
                    }
                }
            }

            Rectangle {
                id: channelPane
                color: U.Theme.sidebar
                visible: root.channelsOpen && !root.narrow
                C.SplitView.preferredWidth: U.Theme.value(root.layoutKey + "channelWidth", 224)
                C.SplitView.minimumWidth: 190
                C.SplitView.maximumWidth: 360
                Loader {
                    anchors.fill: parent
                    sourceComponent: channelContents
                }
            }
        }
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 28
            color: U.Theme.canvas
            U.Divider {
                width: parent.width
            }
            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 16
                anchors.rightMargin: 12
                U.Label {
                    text: controller.follow ? qsTr("Live view") : qsTr("History")
                    color: controller.follow ? U.Theme.success : U.Theme.warning
                    font.pixelSize: 10
                }
                U.Label {
                    visible: root.width > 740
                    text: qsTr("Scroll to zoom · Drag to pan · Double-click to reset")
                    color: U.Theme.muted
                    font.pixelSize: 10
                    Layout.leftMargin: 12
                }
                Item {
                    Layout.fillWidth: true
                }
                U.Label {
                    text: qsTr("Frames %1  /  Buffered %2  /  Gaps %3").arg(controller.totalFrames).arg(controller.bufferedFrames).arg(controller.droppedFrames)
                    font.family: U.Theme.mono
                    font.pixelSize: 10
                    color: U.Theme.muted
                }
            }
        }
    }
    Component {
        id: channelContents
        U.ScrollView {
            id: channelScroll
            anchors.fill: parent
            contentWidth: availableWidth
            ColumnLayout {
                width: channelScroll.availableWidth
                spacing: 0
                RowLayout {
                    Layout.fillWidth: true
                    Layout.margins: 14
                    U.Label {
                        text: qsTr("Channels")
                        font.bold: true
                        Layout.fillWidth: true
                    }
                    U.Label {
                        text: controller.channelCount
                        color: U.Theme.muted
                        font.family: U.Theme.mono
                    }
                }
                U.Label {
                    text: qsTr("Channels appear as data arrives")
                    visible: controller.channelCount === 0
                    Layout.margins: 14
                    Layout.fillWidth: true
                    wrapMode: Text.Wrap
                    color: U.Theme.muted
                }
                Repeater {
                    model: controller.channelModel
                    delegate: Rectangle {
                        id: channel
                        required property string key
                        required property string label
                        required property string unit
                        required property string groupKey
                        required property color channelColor
                        required property bool channelVisible
                        required property var latestValue
                        required property bool hasValue
                        Layout.fillWidth: true
                        implicitHeight: 66
                        color: "transparent"
                        ColumnLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 12
                            anchors.rightMargin: 12
                            spacing: 0
                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 6
                                Rectangle {
                                    width: 3
                                    Layout.preferredHeight: 22
                                    radius: 1
                                    color: channel.channelColor
                                }
                                U.CheckBox {
                                    checked: channel.channelVisible
                                    text: channel.label
                                    Layout.fillWidth: true
                                    onToggled: controller.setChannelVisible(channel.key, checked)
                                }
                                U.Button {
                                    glyph: "settings"
                                    implicitWidth: 24
                                    implicitHeight: 24
                                    flat: true
                                    hint: qsTr("Channel settings")
                                    onClicked: channelEditor.edit(channel.key, channel.label, channel.channelColor, channel.groupKey)
                                }
                            }
                            U.Label {
                                text: channel.hasValue ? Number(channel.latestValue).toPrecision(6) + (channel.unit ? " " + channel.unit : "") : "—"
                                font.family: U.Theme.mono
                                font.pixelSize: 13
                                color: channel.channelVisible ? U.Theme.text : U.Theme.muted
                                Layout.leftMargin: 29
                                Layout.bottomMargin: 8
                            }
                        }
                        U.Divider {
                            width: parent.width
                            anchors.bottom: parent.bottom
                        }
                    }
                }
                U.Button {
                    text: root.inspectorExpanded ? qsTr("Hide Y-axis settings") : qsTr("Y-axis settings")
                    flat: true
                    Layout.fillWidth: true
                    Layout.margins: 10
                    onClicked: root.inspectorExpanded = !root.inspectorExpanded
                }
                ColumnLayout {
                    visible: root.inspectorExpanded
                    Layout.fillWidth: true
                    Layout.margins: 12
                    spacing: 12
                    Repeater {
                        model: controller.groupInfo
                        ColumnLayout {
                            required property var modelData
                            Layout.fillWidth: true
                            spacing: 6
                            U.Label {
                                text: root.groupName(modelData.label)
                                Layout.fillWidth: true
                                elide: Text.ElideRight
                                font.bold: true
                            }
                            U.CheckBox {
                                text: qsTr("Auto range")
                                checked: modelData.autoRange
                                onToggled: controller.setGroupAutoRange(modelData.key, checked)
                            }
                            U.TextField {
                                id: minimum
                                enabled: !modelData.autoRange
                                Layout.fillWidth: true
                                placeholderText: qsTr("Minimum")
                                text: Number(modelData.minimum).toPrecision(5)
                                validator: DoubleValidator {}
                            }
                            U.TextField {
                                id: maximum
                                enabled: !modelData.autoRange
                                Layout.fillWidth: true
                                placeholderText: qsTr("Maximum")
                                text: Number(modelData.maximum).toPrecision(5)
                                validator: DoubleValidator {}
                            }
                            RowLayout {
                                U.Button {
                                    text: qsTr("Apply")
                                    enabled: !modelData.autoRange
                                    onClicked: controller.setGroupRange(modelData.key, Number(minimum.text), Number(maximum.text))
                                }
                                U.Button {
                                    text: qsTr("Fit data")
                                    flat: true
                                    onClicked: controller.resetGroupRange(modelData.key)
                                }
                            }
                        }
                    }
                }
                Item {
                    Layout.preferredHeight: 16
                }
            }
        }
    }
    C.Drawer {
        id: channelDrawer
        enter: Transition {}
        exit: Transition {}
        objectName: "channelDrawer"
        parent: C.Overlay.overlay
        edge: Qt.RightEdge
        width: Math.min(280, parent.width - 48)
        height: parent.height
        background: Rectangle {
            color: U.Theme.sidebar
            border.color: U.Theme.border
        }
        Loader {
            anchors.fill: parent
            active: channelDrawer.visible
            sourceComponent: channelContents
        }
    }
    function openChannels() {
        channelDrawer.open();
    }
    U.Dialog {
        id: channelEditor
        parent: C.Overlay.overlay
        anchors.centerIn: parent
        width: Math.min(380, parent.width - 32)
        height: Math.min(parent.height - 24, 430)
        title: qsTr("Channel settings")
        standardButtons: C.Dialog.Ok | C.Dialog.Cancel
        property string channelKey
        function edit(key, label, color, group) {
            channelKey = key;
            channelName.text = label;
            channelColor.text = color.toString();
            channelGroup.currentIndex = Math.max(0, controller.groupKeys.indexOf(group));
            open();
        }
        U.ScrollView {
            id: editorScroll
            anchors.fill: parent
            contentWidth: availableWidth
            ColumnLayout {
                width: editorScroll.availableWidth
                spacing: 10
                U.Label {
                    text: qsTr("Display name")
                }
                U.TextField {
                    id: channelName
                    Layout.fillWidth: true
                }
                U.Label {
                    text: qsTr("Color")
                }
                U.TextField {
                    id: channelColor
                    Layout.fillWidth: true
                    validator: RegularExpressionValidator {
                        regularExpression: /#[0-9a-fA-F]{6}/
                    }
                }
                U.Label {
                    text: qsTr("Group")
                }
                U.ComboBox {
                    id: channelGroup
                    Layout.fillWidth: true
                    model: controller.groupKeys
                    labels: controller.groupKeys.map(key => root.groupName(key))
                }
                U.Label {
                    text: qsTr("Units come from the data source or the recorded channel metadata.")
                    Layout.fillWidth: true
                    wrapMode: Text.Wrap
                    color: U.Theme.muted
                }
            }
        }
        onAccepted: {
            controller.setChannelLabel(channelKey, channelName.text);
            if (channelColor.acceptableInput)
                controller.setChannelColor(channelKey, channelColor.text);
            controller.setChannelGroup(channelKey, channelGroup.currentText);
        }
    }
    U.Dialog {
        id: plotSettings
        parent: C.Overlay.overlay
        anchors.centerIn: parent
        width: Math.min(400, parent.width - 32)
        height: Math.min(parent.height - 24, 370)
        title: qsTr("Waveform settings")
        standardButtons: C.Dialog.Close
        U.ScrollView {
            id: plotScroll
            anchors.fill: parent
            contentWidth: availableWidth
            ColumnLayout {
                width: plotScroll.availableWidth
                spacing: 12
                U.Label {
                    text: qsTr("Time axis")
                }
                U.ComboBox {
                    Layout.fillWidth: true
                    model: ["device", "host"]
                    labels: [qsTr("Device time"), qsTr("Host time")]
                    currentIndex: controller.timeAxis === "host" ? 1 : 0
                    onActivated: controller.timeAxis = currentIndex ? "host" : "device"
                }
                U.CheckBox {
                    text: qsTr("Plot samples with the algorithm disabled")
                    checked: controller.includeDisabledSamples
                    onToggled: controller.includeDisabledSamples = checked
                }
                U.Button {
                    text: qsTr("Follow latest data")
                    onClicked: {
                        controller.follow = true;
                        controller.paused = false;
                    }
                }
                U.Button {
                    text: qsTr("Fit all Y axes")
                    onClicked: root.activeGroups.forEach(g => controller.resetGroupRange(g.key))
                }
            }
        }
    }
}
