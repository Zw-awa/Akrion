#include "gui/appearance.h"
#include "host/runtime.h"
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
    if (app.arguments().size() != 4)
        return 1;
    QTemporaryDir home;
    if (!home.isValid())
        return 2;
    qunsetenv("AKRION_TEST_FAIL");
    qunsetenv("AKRION_TEST_PANELS");
    qunsetenv("AKRION_TEST_STOP_LOG");
    const auto empty = home.path() + "/no-defaults";
    akrion::gui::Appearance preferences(home.path());
    qmlRegisterSingletonInstance("Akrion.Ui", 1, 0, "Preferences", &preferences);
    {
        akrion::host::Runtime host(false, home.path(), empty);
        if (!host.initialize() || !host.install(app.arguments().at(1)) ||
            !host.install(app.arguments().at(3)))
            return 3;
    }
    // Serial capability is independently installable, even with no decoder.
    {
        akrion::host::Runtime host(true, home.path(), empty);
        if (!host.initialize() || host.execute({"doctor"}) != 0 ||
            host.execute({"ports"}) != 0 || host.execute({"fixture-serial-check"}) != 0 ||
            host.panels().size() != 1)
            return 4;
        const auto panel = host.panels().first().toMap();
        auto controller = panel.value("controller").value<QObject *>();
        if (!controller || panel.value("key") != "akrion.serial/connection" ||
            panel.value("primary").toBool() || controller->property("running").toBool() ||
            !controller->property("decoders").toStringList().isEmpty())
            return 5;
        QQmlEngine engine;
        engine.addImportPath("qrc:/qt/qml");
        bool warnings = false;
        QObject::connect(&engine, &QQmlEngine::warnings, [&](const QList<QQmlError> &errors) {
            warnings = true;
            for (const auto &error : errors)
                QTextStream(stderr) << error.toString() << Qt::endl;
        });
        QQmlComponent component(&engine, panel.value("url").toUrl(), QQmlComponent::PreferSynchronous);
        std::unique_ptr<QObject> view(component.createWithInitialProperties({
            {"controller", QVariant::fromValue(controller)}, {"width", 272}}));
        if (!view) {
            for (const auto &error : component.errors())
                QTextStream(stderr) << error.toString() << Qt::endl;
            return 6;
        }
        bool started = true;
        const QVariantMap invalid{{"baud", 0}};
        const QString decoder = "akrion.ndjson";
        if (!QMetaObject::invokeMethod(controller, "start", Q_RETURN_ARG(bool, started),
                                      Q_ARG(QVariantMap, invalid), Q_ARG(QString, decoder)) ||
            started || controller->property("running").toBool() ||
            controller->property("message").toString() != "Invalid serial settings")
            return 7;
        for (const auto &mode : {"dark", "system", "light"}) {
            preferences.setThemeMode(mode);
            view->setProperty("visible", false);
            app.processEvents();
            view->setProperty("visible", true);
            if (host.panels().first().toMap().value("controller").value<QObject *>() != controller)
                return 8;
        }
        if (warnings || !host.install(app.arguments().at(2)))
            return 9;
    } // QML objects are destroyed before the host and its plugin controller.
    {
        akrion::host::Runtime host(true, home.path(), empty);
        if (!host.initialize() || host.panels().size() != 1)
            return 10;
        auto controller = host.panels().first().toMap().value("controller").value<QObject *>();
        if (!controller->property("decoders").toStringList().contains("akrion.ndjson") ||
            !host.uninstall("akrion.serial") || !host.commands().contains("ports") ||
            host.panels().size() != 1)
            return 11;
    }
    {
        akrion::host::Runtime host(true, home.path(), empty);
        if (!host.initialize() || !host.panels().isEmpty() || host.commands().contains("ports") ||
            host.execute({"fixture-serial-check"}) != 1 || host.execute({"fixture-ping"}) != 0)
            return 12;
    }
    QTextStream(stdout) << "Serial registration, invalid settings, panel loading and removal passed; no hardware opened\n";
    return 0;
}
