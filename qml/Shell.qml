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
    property bool diagnosticsOpen: false
    property var diagnosticLines: []
    function toggleSidebar() {
        U.Preferences.setValue("sidebarOpen", !sidebarOpen);
    }
    function activity(panel) {
        return panel.activityProperty && panel.controller[panel.activityProperty] ? panel.activeLabel : panel.idleLabel;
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
                hint: "显示或收起工具栏 · Ctrl+B"
                onClicked: window.toggleSidebar()
                enabled: window.tools.length > 0
            }
            U.Label {
                id: workspaceTitle
                Layout.fillHeight: true
                verticalAlignment: Text.AlignVCenter
                text: window.mains.length ? window.mains[window.mainIndex].title + " / 工作台" : "工作台"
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
                text: "重启后应用插件变更"
                visible: runtime.pending && window.width > 850
                color: U.Theme.warning
            }
            U.Button {
                text: "插件"
                glyph: "grid"
                flat: true
                onClicked: plugins.open()
            }
            U.Button {
                glyph: "settings"
                flat: true
                hint: "设置 · Ctrl+,"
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
                    text: "最小化"
                    onClicked: window.showMinimized()
                }
                U.WindowButton {
                    objectName: "windowMaximize"
                    glyph: window.visibility === Window.Maximized ? "restore" : "maximize"
                    text: window.visibility === Window.Maximized ? "还原" : "最大化"
                    onClicked: frame.toggleMaximized()
                }
                U.WindowButton {
                    objectName: "windowClose"
                    glyph: "close"
                    text: "关闭"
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
                                hint: modelData.title + (window.activity(modelData) ? " · " + window.activity(modelData) : "")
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
                                text: window.tools.length ? window.tools[window.toolIndex].title : ""
                                font.bold: true
                                Layout.fillWidth: true
                            }
                            U.Button {
                                glyph: "close"
                                flat: true
                                hint: "收起工具栏"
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
                                text: modelData.title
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
                                text: runtime.panels.length ? "为工作台添加一个视图" : "从一个插件开始"
                                font.pixelSize: 20
                                font.bold: true
                                Layout.alignment: Qt.AlignHCenter
                            }
                            U.Label {
                                text: "安装你需要的工具，组成自己的工作台。"
                                color: U.Theme.muted
                                Layout.fillWidth: true
                                wrapMode: Text.Wrap
                                horizontalAlignment: Text.AlignHCenter
                            }
                            U.Button {
                                text: "管理插件"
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
                    text: window.diagnosticLines.join("\n") || "暂无诊断信息"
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
                text: U.Preferences.error || runtime.message || "就绪"
                elide: Text.ElideRight
                Layout.fillWidth: true
                font.pixelSize: 11
                color: U.Preferences.error ? U.Theme.error : U.Theme.muted
            }
            U.Button {
                text: window.diagnosticsOpen ? "收起诊断" : "诊断"
                flat: true
                implicitHeight: 24
                onClicked: window.diagnosticsOpen = !window.diagnosticsOpen
            }
        }
    }
    FolderDialog {
        id: folder
        title: "选择插件文件夹"
        onAccepted: runtime.install(selectedFolder.toString())
    }
    U.Dialog {
        id: settings
        objectName: "settingsDialog"
        anchors.centerIn: parent
        width: Math.min(window.width - 32, 480)
        height: Math.min(parent.height - 24, 420)
        title: "设置"
        standardButtons: C.Dialog.Close
        U.ScrollView {
            id: settingsScroll
            anchors.fill: parent
            contentWidth: availableWidth
            ColumnLayout {
                width: settingsScroll.availableWidth
                spacing: 16
                U.Label {
                    text: "外观"
                    font.bold: true
                }
                U.Label {
                    text: "选择适合当前环境的工作台主题。"
                    color: U.Theme.muted
                }
                U.ComboBox {
                    objectName: "themeSelector"
                    Layout.fillWidth: true
                    model: ["浅色", "深色", "跟随系统"]
                    currentIndex: ["light", "dark", "system"].indexOf(U.Preferences.themeMode)
                    onActivated: U.Preferences.themeMode = ["light", "dark", "system"][currentIndex]
                }
                U.Divider {
                    Layout.fillWidth: true
                }
                U.Label {
                    text: "工作区布局"
                    font.bold: true
                }
                U.Button {
                    text: "重置布局"
                    onClicked: U.Preferences.resetLayout()
                }
                U.Label {
                    text: "恢复侧栏宽度、面板选择和通道栏显示。"
                    wrapMode: Text.Wrap
                    Layout.fillWidth: true
                    color: U.Theme.muted
                }
            }
        }
    }
    U.Dialog {
        id: plugins
        objectName: "pluginsDialog"
        anchors.centerIn: parent
        width: Math.min(window.width - 32, 720)
        height: Math.min(parent.height - 24, 560)
        title: "插件"
        standardButtons: C.Dialog.Close
        ColumnLayout {
            anchors.fill: parent
            spacing: 12
            RowLayout {
                Layout.fillWidth: true
                U.Button {
                    text: "安装本地插件"
                    primary: true
                    onClicked: folder.open()
                }
                U.Button {
                    text: "恢复默认组合"
                    onClicked: restore.open()
                }
                Item {
                    Layout.fillWidth: true
                }
            }
            U.Label {
                text: "启停与安装变更在重启后生效。请只安装可信的原生插件。"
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
                                        text: modelData.name
                                        font.bold: true
                                    }
                                    U.Label {
                                        text: modelData.id + " · " + (modelData.active ? "运行中" : "未运行") + (!modelData.installed ? " · 待卸载" : "")
                                        font.pixelSize: 11
                                        color: U.Theme.muted
                                        Layout.fillWidth: true
                                        elide: Text.ElideRight
                                    }
                                    U.Label {
                                        text: modelData.error
                                        visible: text.length > 0
                                        wrapMode: Text.Wrap
                                        Layout.fillWidth: true
                                        color: U.Theme.error
                                    }
                                }
                                U.Button {
                                    text: modelData.enabled ? "停用" : "启用"
                                    enabled: modelData.installed
                                    onClicked: modelData.enabled ? confirm.change(modelData.id, false) : runtime.setEnabled(modelData.id, true)
                                }
                                U.Button {
                                    text: "卸载"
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
                        text: "尚未安装插件"
                        visible: runtime.plugins.length === 0
                        padding: 24
                        color: U.Theme.muted
                    }
                }
            }
            U.Label {
                text: runtime.message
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
        title: "确认插件变更"
        standardButtons: C.Dialog.Ok | C.Dialog.Cancel
        property string pluginId
        property bool removing
        property string detail
        function change(id, remove) {
            pluginId = id;
            removing = remove;
            const deps = runtime.dependents(id);
            detail = (remove ? "卸载 " : "停用 ") + id + "。\n" + (deps.length ? "同时停用依赖插件：\n" + deps.join("\n") + "\n" : "") + "重启后生效，数据与设置保留。";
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
        title: "恢复默认组合"
        standardButtons: C.Dialog.Ok | C.Dialog.Cancel
        U.Label {
            width: parent.width
            wrapMode: Text.Wrap
            text: "重新安装并启用官方插件，重启后生效。\n实验数据和第三方插件会保留。"
        }
        onAccepted: runtime.restoreDefaults()
    }
}
