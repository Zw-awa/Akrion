import QtQuick
import QtQuick.Controls as C
import QtQuick.Layouts
import QtQuick.Dialogs
import Akrion.Ui as U
import Akrion.Window 1.0

C.ApplicationWindow {
    id: window
    visible: true
    width: 1280
    height: 800
    minimumWidth: 640
    minimumHeight: 400
    title: "Akrion"
    flags: Qt.Window | Qt.FramelessWindowHint | Qt.WindowMinMaxButtonsHint | Qt.WindowCloseButtonHint
    WindowFrame {
        id: frame
        objectName: "windowFrame"
        window: window
        titleArea: Qt.rect(workspaceTitle.x + 14, 0, workspaceTitle.width, 44)
    }
    color: U.Theme.canvas
    font.family: U.Theme.fontFamily
    font.pixelSize: 12
    palette.window: U.Theme.canvas
    palette.windowText: U.Theme.text
    palette.base: U.Theme.canvas
    palette.text: U.Theme.text
    palette.button: U.Theme.surface
    palette.buttonText: U.Theme.text
    palette.highlight: U.Theme.accent
    palette.highlightedText: "white"
    palette.mid: U.Theme.border
    property var tools: runtime.panels.filter(p => !p.primary)
    property var mains: runtime.panels.filter(p => p.primary)
    property string toolKey: U.Theme.value("selectedTool", "")
    property string mainKey: U.Theme.value("selectedMain", "")
    property int toolIndex: Math.max(0, tools.findIndex(p => p.key === toolKey))
    property int mainIndex: Math.max(0, mains.findIndex(p => p.key === mainKey))
    property bool sidebarOpen: U.Theme.value("sidebarOpen", true)
    readonly property var pluginNames: ({
        "akrion.serial": qsTr("Serial capture"),
        "akrion.ndjson": qsTr("NDJSON decoder"),
        "akrion.algorithms": qsTr("Algorithm demo"),
        "akrion.records": qsTr("Record and replay"),
        "akrion.waveform": qsTr("Waveform")
    })
    property bool diagnosticsOpen: false
    property var diagnosticLines: []
    function toggleSidebar() {
        U.Preferences.setValue("sidebarOpen", !sidebarOpen);
    }
    // An empty uiLanguage unloads the previous catalog and restores English source text.
    function applyLanguage() {
        Qt.uiLanguage = U.Preferences.uiLanguage === "en" ? "" : U.Preferences.uiLanguage;
    }
    Component.onCompleted: applyLanguage()
    Connections {
        target: U.Preferences
        function onLanguageChanged() { window.applyLanguage(); }
    }
    function panelTitle(panel) {
        return qsTranslate("Panels", panel.title);
    }
    function activity(panel) {
        const label = panel.activityProperty && panel.controller[panel.activityProperty] ? panel.activeLabel : panel.idleLabel;
        return qsTranslate("Panels", label);
    }
    function openSettings() {
        settings.open();
    }
    function openPlugins() {
        plugins.open();
    }
    Connections {
        target: runtime
        function onChanged() {
            if (runtime.message && diagnosticLines[diagnosticLines.length - 1] !== runtime.message)
                diagnosticLines = diagnosticLines.concat([runtime.message]).slice(-100);
        }
    }
    Shortcut {
        sequence: "Ctrl+B"
        onActivated: window.toggleSidebar()
    }
    Shortcut {
        sequence: "Ctrl+,"
        onActivated: settings.open()
    }
    header: Rectangle {
        id: titleBar
        objectName: "titleBar"
        height: 44
        color: U.Theme.sidebar
        // Child controls take pointer input; only the unused title area drags.
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 14
            anchors.rightMargin: 0
            spacing: 8
            U.Icon {
                name: "wave"
                color: U.Theme.accent
                Layout.preferredWidth: 20
                Layout.preferredHeight: 20
            }
            U.Label {
                text: "Akrion"
                font.pixelSize: 17
                font.bold: true
            }
            U.Divider {
                Layout.preferredHeight: 18
            }
            U.Button {
                glyph: "sidebar"
                flat: true
                hint: qsTr("Toggle tools · Ctrl+B")
                onClicked: window.toggleSidebar()
                enabled: window.tools.length > 0
            }
            U.Label {
                id: workspaceTitle
                Layout.fillHeight: true
                verticalAlignment: Text.AlignVCenter
                text: window.mains.length ? qsTr("%1 / Workbench").arg(window.panelTitle(window.mains[window.mainIndex])) : qsTr("Workbench")
                color: U.Theme.muted
                Layout.fillWidth: true
                elide: Text.ElideRight
                MouseArea {
                    objectName: "titleDragArea"
                    enabled: !frame.nativeResize
                    anchors.fill: parent
                    acceptedButtons: Qt.LeftButton | Qt.RightButton
                    property point pressPoint
                    property bool moving: false
                    onPressed: mouse => {
                        pressPoint = Qt.point(mouse.x, mouse.y);
                        moving = false;
                    }
                    onPositionChanged: mouse => {
                        if (pressed && (pressedButtons & Qt.LeftButton) && !moving && Math.abs(mouse.x - pressPoint.x) + Math.abs(mouse.y - pressPoint.y) > Qt.styleHints.startDragDistance) {
                            moving = true;
                            frame.move();
                        }
                    }
                    onDoubleClicked: mouse => {
                        if (mouse.button === Qt.LeftButton)
                            frame.toggleMaximized();
                    }
                    onClicked: mouse => {
                        if (mouse.button === Qt.RightButton)
                            frame.systemMenu();
                    }
                }
            }
            U.Label {
                text: qsTr("Restart to apply plugin changes")
                visible: runtime.pending && window.width > 850
                color: U.Theme.warning
            }
            U.Button {
                text: qsTr("Plugins")
                glyph: "grid"
                flat: true
                onClicked: plugins.open()
            }
            U.Button {
                glyph: "settings"
                flat: true
                hint: qsTr("Settings · Ctrl+,")
                onClicked: settings.open()
            }
            U.Divider {
                Layout.preferredHeight: 18
                Layout.leftMargin: 4
            }
            Row {
                Layout.fillHeight: true
                U.WindowButton {
                    objectName: "windowMinimize"
                    glyph: "minimize"
                    text: qsTr("Minimize")
                    onClicked: window.showMinimized()
                }
                U.WindowButton {
                    objectName: "windowMaximize"
                    glyph: window.visibility === Window.Maximized ? "restore" : "maximize"
                    text: window.visibility === Window.Maximized ? qsTr("Restore") : qsTr("Maximize")
                    onClicked: frame.toggleMaximized()
                }
                U.WindowButton {
                    objectName: "windowClose"
                    glyph: "close"
                    text: qsTr("Close")
                    destructive: true
                    onClicked: window.close()
                }
            }
        }
        U.Divider {
            anchors.bottom: parent.bottom
            width: parent.width
        }
    }
    // Platforms without native non-client hit-testing use Qt's system resize
    // operation as well. Keeping these on the overlay protects the corners.
    Repeater {
        model: frame.nativeResize ? [] : [Qt.TopEdge, Qt.BottomEdge, Qt.LeftEdge, Qt.RightEdge, Qt.TopEdge | Qt.LeftEdge, Qt.TopEdge | Qt.RightEdge, Qt.BottomEdge | Qt.LeftEdge, Qt.BottomEdge | Qt.RightEdge]
        MouseArea {
            required property int modelData
            parent: C.Overlay.overlay
            enabled: window.visibility !== Window.Maximized
            z: 100
            readonly property bool horizontal: modelData & (Qt.LeftEdge | Qt.RightEdge)
            readonly property bool vertical: modelData & (Qt.TopEdge | Qt.BottomEdge)
            width: horizontal ? 6 : parent.width - 12
            height: vertical ? 6 : parent.height - 12
            x: modelData & Qt.RightEdge ? parent.width - width : horizontal ? 0 : 6
            y: modelData & Qt.BottomEdge ? parent.height - height : vertical ? 0 : 6
            cursorShape: horizontal && vertical ? ((modelData === (Qt.TopEdge | Qt.LeftEdge) || modelData === (Qt.BottomEdge | Qt.RightEdge)) ? Qt.SizeFDiagCursor : Qt.SizeBDiagCursor) : horizontal ? Qt.SizeHorCursor : Qt.SizeVerCursor
            onPressed: frame.resize(modelData)
        }
    }
    ColumnLayout {
        anchors.fill: parent
        spacing: 0
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0
            Rectangle {
                visible: window.tools.length > 0
                Layout.preferredWidth: 48
                Layout.fillHeight: true
                color: U.Theme.sidebar
                Column {
                    anchors.top: parent.top
                    anchors.topMargin: 10
                    width: parent.width
                    spacing: 8
                    Repeater {
                        model: window.tools
                        delegate: Item {
                            required property var modelData
                            required property int index
                            width: 48
                            height: 52
                            Rectangle {
                                width: 2
                                height: 28
                                anchors.left: parent.left
                                anchors.verticalCenter: parent.verticalCenter
                                color: U.Theme.accent
                                visible: window.toolIndex === index && window.sidebarOpen
                            }
                            U.Button {
                                anchors.horizontalCenter: parent.horizontalCenter
                                width: 36
                                height: 34
                                glyph: modelData.icon
                                flat: true
                                checked: window.toolIndex === index && window.sidebarOpen
                                hint: window.panelTitle(modelData) + (window.activity(modelData) ? " · " + window.activity(modelData) : "")
                                onClicked: {
                                    if (window.toolIndex === index)
                                        window.toggleSidebar();
                                    else {
                                        U.Preferences.setValue("selectedTool", modelData.key);
                                        U.Preferences.setValue("sidebarOpen", true);
                                    }
                                }
                            }
                            U.Label {
                                anchors.bottom: parent.bottom
                                anchors.horizontalCenter: parent.horizontalCenter
                                font.pixelSize: 9
                                text: window.activity(modelData)
                                color: modelData.activityProperty && modelData.controller[modelData.activityProperty] ? U.Theme.success : U.Theme.muted
                            }
                        }
                    }
                }
                U.Divider {
                    anchors.right: parent.right
                    height: parent.height
                }
            }
            C.SplitView {
                id: split
                Layout.fillWidth: true
                Layout.fillHeight: true
                onResizingChanged: if (!resizing && toolPane.visible)
                    U.Preferences.setValue("sidebarWidth", toolPane.width)
                handle: Rectangle {
                    implicitWidth: 4
                    color: C.SplitHandle.pressed ? U.Theme.accent : C.SplitHandle.hovered ? U.Theme.hover : U.Theme.border
                }
                Rectangle {
                    id: toolPane
                    visible: window.tools.length > 0 && window.sidebarOpen
                    C.SplitView.preferredWidth: Math.min(U.Theme.value("sidebarWidth", 272), window.width * 0.42)
                    C.SplitView.minimumWidth: 200
                    C.SplitView.maximumWidth: Math.min(420, window.width * 0.48)
                    color: U.Theme.sidebar
                    ColumnLayout {
                        anchors.fill: parent
                        spacing: 0
                        RowLayout {
                            Layout.fillWidth: true
                            Layout.margins: 16
                            U.Label {
                                text: window.tools.length ? window.panelTitle(window.tools[window.toolIndex]) : ""
                                font.bold: true
                                Layout.fillWidth: true
                            }
                            U.Button {
                                glyph: "close"
                                flat: true
                                hint: qsTr("Collapse tools")
                                implicitHeight: 24
                                implicitWidth: 24
                                onClicked: window.toggleSidebar()
                            }
                        }
                        StackLayout {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            currentIndex: window.toolIndex
                            Repeater {
                                model: window.tools
                                U.ScrollView {
                                    id: toolScroll
                                    required property var modelData
                                    contentWidth: availableWidth
                                    Loader {
                                        objectName: "panel:" + modelData.key
                                        width: toolScroll.availableWidth
                                        Component.onCompleted: setSource(modelData.url, {
                                            controller: modelData.controller
                                        })
                                        height: item ? item.implicitHeight : 0
                                    }
                                }
                            }
                        }
                    }
                }
                ColumnLayout {
                    C.SplitView.fillWidth: true
                    C.SplitView.minimumWidth: 280
                    spacing: 0
                    RowLayout {
                        visible: window.mains.length > 1
                        Layout.fillWidth: true
                        spacing: 0
                        Repeater {
                            model: window.mains
                            U.Button {
                                required property var modelData
                                required property int index
                                text: window.panelTitle(modelData)
                                flat: true
                                checked: index === window.mainIndex
                                onClicked: U.Preferences.setValue("selectedMain", modelData.key)
                            }
                        }
                        Item {
                            Layout.fillWidth: true
                        }
                    }
                    StackLayout {
                        visible: window.mains.length > 0
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        currentIndex: window.mainIndex
                        Repeater {
                            model: window.mains
                            Loader {
                                required property var modelData
                                objectName: "panel:" + modelData.key
                                Component.onCompleted: setSource(modelData.url, {
                                    controller: modelData.controller
                                })
                            }
                        }
                    }
                    Item {
                        visible: window.mains.length === 0
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        ColumnLayout {
                            anchors.centerIn: parent
                            width: Math.min(340, parent.width - 40)
                            spacing: 14
                            U.Icon {
                                name: "grid"
                                width: 36
                                height: 36
                                color: U.Theme.muted
                                Layout.alignment: Qt.AlignHCenter
                            }
                            U.Label {
                                text: runtime.panels.length ? qsTr("Add a view to the workbench") : qsTr("Start with a plugin")
                                font.pixelSize: 20
                                font.bold: true
                                Layout.alignment: Qt.AlignHCenter
                            }
                            U.Label {
                                text: qsTr("Install tools to customize your workbench.")
                                color: U.Theme.muted
                                Layout.fillWidth: true
                                wrapMode: Text.Wrap
                                horizontalAlignment: Text.AlignHCenter
                            }
                            U.Button {
                                text: qsTr("Manage plugins")
                                primary: true
                                Layout.alignment: Qt.AlignHCenter
                                onClicked: plugins.open()
                            }
                        }
                    }
                }
            }
        }
        Rectangle {
            visible: window.diagnosticsOpen
            Layout.fillWidth: true
            Layout.preferredHeight: Math.min(160, window.height / 3)
            color: U.Theme.surface
            U.ScrollView {
                anchors.fill: parent
                anchors.margins: 12
                C.TextArea {
                    readOnly: true
                    wrapMode: TextEdit.Wrap
                    font.family: U.Theme.mono
                    font.pixelSize: 12
                    color: U.Theme.text
                    text: window.diagnosticLines.map(line => qsTranslate("Status", line)).join("\n") || qsTr("No diagnostics yet")
                    background: Item {}
                }
            }
        }
    }
    footer: Rectangle {
        height: 28
        color: U.Theme.sidebar
        U.Divider {
            width: parent.width
        }
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 12
            anchors.rightMargin: 10
            spacing: 8
            U.Icon {
                name: "info"
                width: 14
                height: 14
                color: U.Theme.muted
            }
            U.Label {
                text: qsTranslate("Status", U.Preferences.error || runtime.message) || qsTr("Ready")
                elide: Text.ElideRight
                Layout.fillWidth: true
                font.pixelSize: 11
                color: U.Preferences.error ? U.Theme.error : U.Theme.muted
            }
            U.Button {
                text: window.diagnosticsOpen ? qsTr("Hide diagnostics") : qsTr("Diagnostics")
                flat: true
                implicitHeight: 24
                onClicked: window.diagnosticsOpen = !window.diagnosticsOpen
            }
        }
    }
    FolderDialog {
        id: folder
        title: qsTr("Select plugin folder")
        property string updateId: ""
        onAccepted: {
            if (updateId)
                runtime.updatePlugin(updateId, selectedFolder.toString());
            else
                runtime.install(selectedFolder.toString());
        }
    }
    U.Dialog {
        id: settings
        objectName: "settingsDialog"
        anchors.centerIn: parent
        width: Math.min(window.width - 32, 480)
        height: Math.min(parent.height - 24, 550)
        title: qsTr("Settings")
        standardButtons: C.Dialog.Close
        property int section: 0
        onOpened: section = 0
        onSectionChanged: {
            backupFeedback.stop();
            if (section === 2)
                U.Preferences.refreshBackup();
        }
        Timer {
            id: backupFeedback
            interval: 4000
            property bool restored
        }
        function applyBackup(action) {
            backupFeedback.stop();
            const restore = action === "restore";
            const success = restore ? U.Preferences.restoreBackup() : U.Preferences.createBackup(action === "replace");
            if (success) {
                backupFeedback.restored = restore;
                backupFeedback.start();
            }
        }
        ColumnLayout {
            anchors.fill: parent
            spacing: 14
            RowLayout {
                Layout.fillWidth: true
                Repeater {
                    model: [qsTr("General"), qsTr("Updates"), qsTr("Data")]
                    U.Button {
                        required property string modelData
                        required property int index
                        Layout.fillWidth: true
                        Layout.preferredWidth: 1
                        text: modelData
                        flat: true
                        checked: settings.section === index
                        onClicked: settings.section = index
                    }
                }
            }
            U.ScrollView {
                id: settingsScroll
                Layout.fillWidth: true
                Layout.fillHeight: true
                contentWidth: availableWidth
                ColumnLayout {
                    width: settingsScroll.availableWidth
                    spacing: 12
                    ColumnLayout {
                        Layout.fillWidth: true
                        visible: settings.section === 0
                        spacing: 10
                        U.Label {
                            text: qsTr("Language")
                            font.bold: true
                        }
                        U.ComboBox {
                            objectName: "languageSelector"
                            Layout.fillWidth: true
                            Accessible.name: qsTr("Language")
                            readonly property var codes: ["system", "zh-CN", "en"]
                            model: codes
                            labels: [qsTr("Follow system"), "简体中文", "English"]
                            currentIndex: codes.indexOf(U.Preferences.language)
                            onActivated: index => U.Preferences.language = codes[index]
                        }
                        U.Divider {
                            Layout.fillWidth: true
                        }
                        U.Label {
                            text: qsTr("Appearance")
                            font.bold: true
                        }
                        U.Label {
                            text: qsTr("Choose a workbench theme.")
                            color: U.Theme.muted
                        }
                        U.ComboBox {
                            objectName: "themeSelector"
                            Layout.fillWidth: true
                            model: ["light", "dark", "system"]
                            labels: [qsTr("Light"), qsTr("Dark"), qsTr("Follow system")]
                            currentIndex: model.indexOf(U.Preferences.themeMode)
                            onActivated: U.Preferences.themeMode = model[currentIndex]
                        }
                        U.Divider {
                            Layout.fillWidth: true
                        }
                        U.Label {
                            text: qsTr("Workspace layout")
                            font.bold: true
                        }
                        U.Button {
                            text: qsTr("Reset layout")
                            onClicked: U.Preferences.resetLayout()
                        }
                        U.Label {
                            text: qsTr("Restore sidebar widths, selected panels and channel visibility.")
                            wrapMode: Text.Wrap
                            Layout.fillWidth: true
                            color: U.Theme.muted
                        }
                    }
                    ColumnLayout {
                        Layout.fillWidth: true
                        visible: settings.section === 1
                        spacing: 12
                        U.Label {
                            text: qsTr("Updates") + " · " + Qt.application.version
                            font.bold: true
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            U.ComboBox {
                                id: updateChannel
                                objectName: "updateChannel"
                                Layout.fillWidth: true
                                Accessible.name: qsTr("Update channel")
                                model: ["stable", "preview"]
                                labels: [qsTr("Stable"), qsTr("Include previews")]
                                currentIndex: U.Preferences.updateChannel === "preview" ? 1 : 0
                                enabled: !runtime.updates.busy
                                onActivated: index => U.Preferences.updateChannel = model[index]
                            }
                            U.Button {
                                text: qsTr("Check for updates")
                                enabled: !runtime.updates.busy
                                onClicked: runtime.updates.check(updateChannel.model[updateChannel.currentIndex])
                            }
                        }
                        U.Label {
                            id: updateStatus
                            readonly property var result: runtime.updates.result
                            readonly property var formats: Object.keys(result.assets || {})
                            readonly property string updateState: result.channel && result.channel !== updateChannel.model[updateChannel.currentIndex] ? "" : (result.status || "")
                            Layout.fillWidth: true
                            wrapMode: Text.Wrap
                            textFormat: Text.PlainText
                            visible: text.length > 0
                            text: {
                                switch (updateState) {
                                case "checking": return qsTr("Checking GitHub Releases…");
                                case "current": return qsTr("You have the latest version.");
                                case "empty": return qsTr("No releases on this channel yet.");
                                case "available": return qsTr("Akrion %1 is available.").arg(result.latest);
                                case "downloading": return qsTr("Downloading and verifying SHA-256…");
                                case "downloaded": return qsTr("Verified download saved to %1").arg(result.path);
                                case "error": return qsTr("Update failed: %1").arg(result.error);
                                default: return "";
                                }
                            }
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            visible: updateStatus.updateState === "available"
                            U.ComboBox {
                                id: updateFormat
                                Layout.fillWidth: true
                                visible: updateStatus.formats.length > 0
                                Accessible.name: qsTr("Package format")
                                model: updateStatus.formats
                                currentIndex: model.length ? 0 : -1
                            }
                            U.Button {
                                visible: updateFormat.visible
                                text: qsTr("Download")
                                onClicked: runtime.updates.download(updateFormat.model[updateFormat.currentIndex], "")
                            }
                            U.Button {
                                text: qsTr("Release notes")
                                onClicked: Qt.openUrlExternally(updateStatus.result.page)
                            }
                        }
                        U.Button {
                            visible: updateStatus.updateState === "downloaded"
                            text: qsTr("Open download folder")
                            onClicked: Qt.openUrlExternally(updateStatus.result.folder)
                        }
                    }
                    ColumnLayout {
                        Layout.fillWidth: true
                        visible: settings.section === 2
                        spacing: 12
                        U.Label {
                            text: qsTr("Profile folder")
                            font.bold: true
                        }
                        U.Label {
                            Layout.fillWidth: true
                            wrapMode: Text.WrapAnywhere
                            textFormat: Text.PlainText
                            text: U.Preferences.profilePath
                            color: U.Theme.muted
                        }
                        U.Button {
                            text: qsTr("Open folder")
                            onClicked: Qt.openUrlExternally(U.Preferences.profileFolder)
                        }
                        U.Divider { Layout.fillWidth: true }
                        U.Label {
                            text: qsTr("Workbench backup")
                            font.bold: true
                        }
                        U.Label {
                            Layout.fillWidth: true
                            wrapMode: Text.Wrap
                            text: qsTr("Save the language, theme, update channel and workspace layout in this profile.")
                            color: U.Theme.muted
                        }
                        U.Label {
                            objectName: "backupStatus"
                            Layout.fillWidth: true
                            wrapMode: Text.Wrap
                            text: {
                                if (backupFeedback.running && !U.Preferences.error)
                                    return backupFeedback.restored ? qsTr("Workbench settings restored.") : qsTr("Backup saved.");
                                return U.Preferences.backupTime ? qsTr("Last backup: %1").arg(U.Preferences.backupTime) : qsTr("No backup yet");
                            }
                        }
                        RowLayout {
                            U.Button {
                                objectName: "createWorkbenchBackup"
                                text: qsTr("Back up now")
                                onClicked: {
                                    if (U.Preferences.backupTime)
                                        confirmBackup.ask(false);
                                    else
                                        settings.applyBackup("create");
                                }
                            }
                            U.Button {
                                objectName: "restoreWorkbenchBackup"
                                text: qsTr("Restore backup")
                                enabled: !!U.Preferences.backupTime && !runtime.updates.busy
                                onClicked: confirmBackup.ask(true)
                            }
                        }
                    }
                    U.Label {
                        visible: !!U.Preferences.error
                        Layout.fillWidth: true
                        wrapMode: Text.Wrap
                        textFormat: Text.PlainText
                        color: U.Theme.error
                        text: qsTranslate("Status", U.Preferences.error)
                    }
                }
            }
        }
    }
    U.Dialog {
        id: confirmBackup
        objectName: "confirmWorkbenchBackup"
        property bool restoring
        function ask(restore) {
            restoring = restore;
            open();
        }
        anchors.centerIn: parent
        width: Math.min(window.width - 32, 420)
        title: restoring ? qsTr("Restore backup") : qsTr("Back up now")
        standardButtons: C.Dialog.Ok | C.Dialog.Cancel
        U.Label {
            width: parent.width
            wrapMode: Text.Wrap
            text: confirmBackup.restoring ? qsTr("Replace your current workbench settings with the backup?") : qsTr("Replace the previous backup with your current workbench settings?")
        }
        onAccepted: settings.applyBackup(restoring ? "restore" : "replace")
    }
    U.Dialog {
        id: plugins
        objectName: "pluginsDialog"
        anchors.centerIn: parent
        width: Math.min(window.width - 32, 720)
        height: Math.min(parent.height - 24, 560)
        title: qsTr("Plugins")
        standardButtons: C.Dialog.Close
        ColumnLayout {
            anchors.fill: parent
            spacing: 12
            RowLayout {
                Layout.fillWidth: true
                U.Button {
                    text: qsTr("Install local plugin")
                    primary: true
                    onClicked: {
                        folder.updateId = "";
                        folder.open();
                    }
                }
                U.Button {
                    text: qsTr("Restore defaults")
                    onClicked: restore.open()
                }
                Item {
                    Layout.fillWidth: true
                }
            }
            U.Label {
                text: qsTr("Restart to apply changes. Install native plugins only from trusted sources.")
                wrapMode: Text.Wrap
                Layout.fillWidth: true
                color: U.Theme.muted
            }
            U.ScrollView {
                id: pluginScroll
                Layout.fillWidth: true
                Layout.fillHeight: true
                contentWidth: availableWidth
                Column {
                    width: pluginScroll.availableWidth
                    spacing: 0
                    Repeater {
                        model: runtime.plugins
                        Rectangle {
                            required property var modelData
                            width: parent.width
                            height: Math.max(76, pluginInfo.implicitHeight + 24)
                            color: "transparent"
                            RowLayout {
                                anchors.fill: parent
                                anchors.margins: 10
                                spacing: 12
                                U.Icon {
                                    name: "grid"
                                    color: U.Theme.muted
                                }
                                ColumnLayout {
                                    id: pluginInfo
                                    Layout.fillWidth: true
                                    spacing: 4
                                    U.Label {
                                        text: window.pluginNames[modelData.id] || modelData.name
                                        font.bold: true
                                    }
                                    U.Label {
                                        text: modelData.id + " · " + modelData.version + " · " + (modelData.origin === "bundled" ? qsTr("Bundled") : modelData.origin === "manual" ? qsTr("Manual") : qsTr("Legacy")) + " · " + (modelData.active ? qsTr("Running") : qsTr("Idle")) + (!modelData.installed ? " · " + qsTr("Pending removal") : "")
                                        font.pixelSize: 11
                                        color: U.Theme.muted
                                        Layout.fillWidth: true
                                        elide: Text.ElideRight
                                    }
                                    RowLayout {
                                        visible: modelData.origin === "manual" && modelData.installed
                                        enabled: !modelData.pending
                                        U.Button {
                                            text: qsTr("Update from folder")
                                            onClicked: {
                                                folder.updateId = modelData.id;
                                                folder.open();
                                            }
                                        }
                                        U.Button {
                                            visible: modelData.rollbackAvailable
                                            text: qsTr("Roll back")
                                            onClicked: runtime.rollbackPlugin(modelData.id)
                                        }
                                    }
                                    U.Label {
                                        text: qsTranslate("Status", modelData.error)
                                        visible: text.length > 0
                                        wrapMode: Text.Wrap
                                        Layout.fillWidth: true
                                        color: U.Theme.error
                                    }
                                }
                                U.Button {
                                    text: modelData.enabled ? qsTr("Disable") : qsTr("Enable")
                                    enabled: modelData.installed
                                    onClicked: modelData.enabled ? confirm.change(modelData.id, false) : runtime.setEnabled(modelData.id, true)
                                }
                                U.Button {
                                    text: qsTr("Uninstall")
                                    flat: true
                                    enabled: modelData.installed
                                    onClicked: confirm.change(modelData.id, true)
                                }
                            }
                            U.Divider {
                                anchors.bottom: parent.bottom
                                width: parent.width
                            }
                        }
                    }
                    U.Label {
                        text: qsTr("No plugins installed")
                        visible: runtime.plugins.length === 0
                        padding: 24
                        color: U.Theme.muted
                    }
                }
            }
            U.Label {
                text: qsTranslate("Status", runtime.message)
                wrapMode: Text.Wrap
                Layout.fillWidth: true
                color: U.Theme.muted
            }
        }
    }
    U.Dialog {
        id: confirm
        anchors.centerIn: parent
        width: Math.min(window.width - 32, 480)
        title: qsTr("Confirm plugin changes")
        standardButtons: C.Dialog.Ok | C.Dialog.Cancel
        property string pluginId
        property bool removing
        property string detail
        function change(id, remove) {
            pluginId = id;
            removing = remove;
            const deps = runtime.dependents(id);
            detail = (remove ? qsTr("Uninstall %1?") : qsTr("Disable %1?")).arg(id) + "\n";
            if (deps.length)
                detail += qsTr("These plugins will also be disabled:") + "\n" + deps.join("\n") + "\n";
            detail += qsTr("Changes apply after restart. Your data and settings are preserved.");
            open();
        }
        U.Label {
            width: parent.width
            text: confirm.detail
            wrapMode: Text.Wrap
        }
        onAccepted: removing ? runtime.uninstall(pluginId, true) : runtime.setEnabled(pluginId, false, true)
    }
    U.Dialog {
        id: restore
        anchors.centerIn: parent
        width: Math.min(window.width - 32, 440)
        title: qsTr("Restore defaults")
        standardButtons: C.Dialog.Ok | C.Dialog.Cancel
        U.Label {
            width: parent.width
            wrapMode: Text.Wrap
            text: qsTr("Reinstall and enable the bundled plugins after restart. Recordings and third-party plugins are preserved.")
        }
        onAccepted: runtime.restoreDefaults()
    }
}
