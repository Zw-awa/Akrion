#include "gui/appearance.h"
#include <QColor>
#include <QGuiApplication>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickStyle>
#include <QTemporaryDir>
#include <QTextStream>
#include <QtQml>
#include <memory>

int main(int argc, char **argv) {
    QQuickStyle::setStyle("Fusion");
    QGuiApplication app(argc, argv);
    QTemporaryDir home;
    if (!home.isValid())
        return 1;
    akrion::gui::Appearance preferences(home.path());
    qmlRegisterSingletonInstance("Akrion.Ui", 1, 0, "Preferences", &preferences);
    QQmlEngine engine;
    engine.addImportPath("qrc:/qt/qml");
    bool warnings = false;
    QObject::connect(&engine, &QQmlEngine::warnings, [&](const QList<QQmlError> &errors) {
        warnings = true;
        for (const auto &error : errors)
            QTextStream(stderr) << error.toString() << Qt::endl;
    });
    QQmlComponent component(&engine);
    component.setData(R"qml(
import QtQuick
import QtQuick.Controls as C
import Akrion.Ui as U
C.ApplicationWindow {
    width: 640
    height: 480
    visible: false
    property color themeCanvas: U.Theme.canvas
    property color themeText: U.Theme.text
    property int savedWidth: U.Theme.value("sample/panel/width", 272)
    U.Label { objectName: "label"; text: "读数 1.25" }
    U.Icon { name: "wave" }
    U.Button { text: "开始"; primary: true }
    U.TextField { objectName: "input"; text: "115200" }
    U.ComboBox { model: ["第一项", "第二项"] }
    U.CheckBox { text: "显示通道"; checked: true }
    U.ScrollBar { size: 0.5 }
    U.ScrollView { width: 200; height: 100; contentWidth: 400; contentHeight: 200 }
    U.Divider { width: 100; height: 1 }
    U.Dialog { title: "设置"; standardButtons: C.Dialog.Ok | C.Dialog.Cancel }
}
)qml", QUrl("qrc:/module-smoke.qml"));
    std::unique_ptr<QObject> root(component.create());
    if (!root) {
        for (const auto &error : component.errors())
            QTextStream(stderr) << error.toString() << Qt::endl;
        return 2;
    }
    auto label = root->findChild<QObject *>("label");
    auto input = root->findChild<QObject *>("input");
    if (!label || !input || root->property("savedWidth").toInt() != 272)
        return 3;
    auto matches = [&](const char *canvas, const char *text) {
        app.processEvents();
        return root->property("themeCanvas").value<QColor>() == QColor(canvas) &&
               root->property("themeText").value<QColor>() == QColor(text) &&
               label->property("color").value<QColor>() == QColor(text) &&
               input->property("color").value<QColor>() == QColor(text);
    };
    if (!matches("#FFFFFF", "#202124"))
        return 4;
    preferences.setThemeMode("dark");
    if (!matches("#1F1F1F", "#CCCCCC"))
        return 5;
    preferences.setValue("sample/panel/width", 304);
    if (root->property("savedWidth").toInt() != 304)
        return 6;
    preferences.setThemeMode("system");
    if (!matches(preferences.dark() ? "#1F1F1F" : "#FFFFFF",
                 preferences.dark() ? "#CCCCCC" : "#202124"))
        return 7;
    preferences.resetLayout();
    preferences.setThemeMode("light");
    if (root->property("savedWidth").toInt() != 272 || !matches("#FFFFFF", "#202124") || warnings)
        return 8;
    QTextStream(stdout) << "Shared controls load and react to theme/layout changes without QML warnings\n";
    return 0;
}
