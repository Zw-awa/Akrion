#include "gui/appearance.h"
#include "gui/windowframe.h"
#include "host/runtime.h"
#include <QFile>
#include <QGuiApplication>
#include <QJsonDocument>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTextStream>
#include <QTimer>
#include <QtQml>
int main(int argc, char **argv) {
    QQuickStyle::setStyle("Fusion");
    QGuiApplication app(argc, argv);
    qmlRegisterType<akrion::gui::WindowFrame>("Akrion.Window", 1, 0, "WindowFrame");
    app.setOrganizationName("Akrion");
    app.setApplicationName("akrion");
    app.setApplicationVersion(AKRION_VERSION);
    akrion::host::Runtime runtime(true, akrion::host::Runtime::defaultRoot(),
                                  akrion::host::Runtime::defaultBundles());
    bool loaded = runtime.initialize(app.arguments().contains("--safe"));
    akrion::gui::Appearance appearance(akrion::host::Runtime::defaultRoot());
    qmlRegisterSingletonInstance("Akrion.Ui", 1, 0, "Preferences", &appearance);
    QQmlApplicationEngine engine;
    engine.addImportPath("qrc:/qt/qml");
    engine.rootContext()->setContextProperty("runtime", &runtime);
    bool qmlErrors = false;
    QObject::connect(&engine, &QQmlEngine::warnings, &app, [&](const QList<QQmlError> &errors) {
        if (!errors.isEmpty())
            qmlErrors = true;
    });
    engine.load(QUrl("qrc:/qml/qml/Shell.qml"));
    if (engine.rootObjects().isEmpty())
        return 2;
    if (app.arguments().contains("--smoke-test")) {
        const auto testSize = qEnvironmentVariable("AKRION_TEST_SIZE").split('x');
        if (testSize.size() == 2) {
            engine.rootObjects().first()->setProperty("width", testSize[0].toInt());
            engine.rootObjects().first()->setProperty("height", testSize[1].toInt());
        }
        const auto theme = qEnvironmentVariable("AKRION_TEST_THEME");
        if (!theme.isEmpty())
            appearance.setThemeMode(theme);
        const auto selected = qEnvironmentVariable("AKRION_TEST_TOOL");
        if (!selected.isEmpty())
            appearance.setValue("selectedTool", selected);
        QTimer::singleShot(100, &app, [&] {
            if (runtime.commands().contains("demo") &&
                !qEnvironmentVariableIsSet("AKRION_TEST_EMPTY")) {
                QStringList args{"demo", "--duration",
                                 qEnvironmentVariable("AKRION_TEST_DURATION", "0.1"), "--json"};
                const auto config = qEnvironmentVariable("AKRION_TEST_CONFIG");
                if (!config.isEmpty())
                    args << "--config" << config;
                int result = runtime.execute(args);
                if (result != 0) {
                    app.exit(3);
                    return;
                }
            }
            const auto viewSeconds = qEnvironmentVariable("AKRION_TEST_WINDOW");
            if (!viewSeconds.isEmpty())
                for (auto panel : runtime.panels()) {
                    auto object = panel.toMap().value("controller").value<QObject *>();
                    if (object && object->metaObject()->indexOfProperty("windowSeconds") >= 0)
                        object->setProperty("windowSeconds", viewSeconds.toDouble());
                }
            const auto dialog = qEnvironmentVariable("AKRION_TEST_DIALOG");
            if (dialog == "settings")
                QMetaObject::invokeMethod(engine.rootObjects().first(), "openSettings");
            if (dialog == "plugins")
                QMetaObject::invokeMethod(engine.rootObjects().first(), "openPlugins");
            QTimer::singleShot(500, &app, [&] {
                for (auto object : engine.rootObjects())
                    if (auto window = qobject_cast<QQuickWindow *>(object)) {
                        auto output = qEnvironmentVariable("AKRION_SCREENSHOT");
                        if (!output.isEmpty())
                            if (!window->grabWindow().save(output))
                                qmlErrors = true;
                        const auto metrics = qEnvironmentVariable("AKRION_TEST_METRICS");
                        if (!metrics.isEmpty()) {
                            auto settings = window->findChild<QObject *>("settingsDialog");
                            QFile file(metrics);
                            if (file.open(QIODevice::WriteOnly))
                                file.write(
                                    QJsonDocument(QJsonObject{{"width", window->width()},
                                                              {"height", window->height()},
                                                              {"device_pixel_ratio",
                                                               window->devicePixelRatio()},
                                                              {"dark", appearance.dark()},
                                                              {"theme", appearance.themeMode()},
                                                              {"language", appearance.uiLanguage()},
                                                              {"settingsTitle", settings ? settings->property("title").toString() : QString()},
                                                              {"panels", runtime.panels().size()}})
                                        .toJson());
                        }
                    }
                app.exit(loaded && !qmlErrors ? 0 : 4);
            });
        });
    }
    return app.exec();
}
