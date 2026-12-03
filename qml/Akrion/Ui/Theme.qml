pragma Singleton
import QtQuick

QtObject {
    readonly property bool dark: Preferences.dark
    readonly property color canvas: dark ? "#1F1F1F" : "#FFFFFF"
    readonly property color sidebar: dark ? "#181818" : "#F6F7F9"
    readonly property color surface: dark ? "#252526" : "#FFFFFF"
    readonly property color border: dark ? "#313131" : "#E1E4E8"
    readonly property color text: dark ? "#CCCCCC" : "#202124"
    readonly property color muted: dark ? "#9D9D9D" : "#687180"
    readonly property color accent: dark ? "#0078D4" : "#2563EB"
    readonly property color accentHover: dark ? "#1688DD" : "#1D4ED8"
    readonly property color accentPressed: dark ? "#0063B1" : "#1E40AF"
    readonly property color hover: dark ? "#2D2D30" : "#EDEFF3"
    readonly property color selected: dark ? "#163650" : "#E8F0FF"
    readonly property color success: dark ? "#73C991" : "#18794E"
    readonly property color warning: dark ? "#E2C08D" : "#986815"
    readonly property color error: dark ? "#F48771" : "#C42B36"
    readonly property color grid: dark ? "#343434" : "#E9EDF2"
    readonly property color minorGrid: dark ? "#292929" : "#F4F6F8"
    readonly property string fontFamily: Qt.platform.os === "windows" ? "Microsoft YaHei UI" : "sans-serif"
    readonly property string mono: Qt.platform.os === "windows" ? "Consolas" : "monospace"
    readonly property int controlHeight: 32
    readonly property int radius: 4
    readonly property var plotColors: ({
            grid: grid,
            minorGrid: minorGrid,
            muted: muted,
            cursor: text,
            error: error,
            warning: warning,
            disabledBand: hover
        })
    function value(key, fallback) {
        return Preferences.layout[key] === undefined ? fallback : Preferences.layout[key];
    }
}
