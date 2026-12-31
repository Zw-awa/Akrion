#include "gui/appearance.h"
#include "gui/windowframe.h"
#include "host/runtime.h"
#include <QEventLoop>
#include <QGuiApplication>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTemporaryDir>
#include <QTextStream>
#include <QTimer>
#include <QtQml>
#ifdef Q_OS_WIN
#include <windows.h>
#endif
void settle(int milliseconds = 60) {
    QEventLoop loop;
    QTimer::singleShot(milliseconds, &loop, &QEventLoop::quit);
    loop.exec();
}
QQuickItem *visualFind(QQuickItem *item, const QString &name) {
    if (item->objectName() == name)
        return item;
    for (auto child : item->childItems())
        if (auto match = visualFind(child, name))
            return match;
    return nullptr;
}
int main(int argc, char **argv) {
    QQuickStyle::setStyle("Fusion");
    QGuiApplication app(argc, argv);
    qmlRegisterType<akrion::gui::WindowFrame>("Akrion.Window", 1, 0, "WindowFrame");
    QTemporaryDir home;
    qputenv("AKRION_STORE", (home.path() + "/runs").toUtf8());
    akrion::host::Runtime runtime(true, home.path(), akrion::host::Runtime::defaultBundles());
    if (!runtime.initialize())
        return 1;
    akrion::gui::Appearance preferences(home.path());
    qmlRegisterSingletonInstance("Akrion.Ui", 1, 0, "Preferences", &preferences);
    QQmlApplicationEngine engine;
    engine.addImportPath("qrc:/qt/qml");
    engine.rootContext()->setContextProperty("runtime", &runtime);
    bool warnings = false;
    QObject::connect(&engine, &QQmlEngine::warnings,
                     [&](const QList<QQmlError> &errors) {
                         warnings = true;
                         for (const auto &error : errors)
                             QTextStream(stderr) << error.toString() << Qt::endl;
                     });
    engine.load(QUrl("qrc:/qml/qml/Shell.qml"));
    if (engine.rootObjects().isEmpty())
        return 2;
    auto root = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
    settle();
    QMap<QString, QObject *> controllers;
    QMap<QString, QObject *> panels;
    for (auto value : runtime.panels()) {
        auto map = value.toMap();
        auto key = map.value("key").toString();
        if (controllers.contains(key) || key.isEmpty())
            return 3;
        controllers.insert(key, map.value("controller").value<QObject *>());
        auto loader = visualFind(root->contentItem(), "panel:" + key);
        if (!loader) {
            QTextStream(stderr) << "Missing loader " << key;
            return 4;
        }
        auto item = loader->property("item").value<QObject *>();
        if (!item)
            return 5;
        panels.insert(key, item);
        if (!map.value("primary").toBool()) {
            preferences.setValue("selectedTool", key);
            settle();
            auto quick = qobject_cast<QQuickItem *>(item);
            if (!quick || quick->width() < 190 || quick->implicitHeight() < 300)
                return 6;
        }
    }
    preferences.resetLayout();
    settle();
    if (root->property("toolIndex").toInt() != 0 ||
        runtime.panels().first().toMap().value("key") != "akrion.serial/connection")
        return 7;
    auto source = controllers.value("akrion.algorithms/demo");
    auto recorder = controllers.value("akrion.records/recording");
    auto wave = controllers.value("akrion.waveform/plot");
    bool ok = false;
    QVariantMap config{{"input", "sine"}, {"noise", "none"}, {"algorithm", "passthrough"}};
    QMetaObject::invokeMethod(source, "start", Q_RETURN_ARG(bool, ok), Q_ARG(QVariantMap, config),
                              Q_ARG(QString, QString("akrion.ndjson")));
    if (!ok)
        return 8;
    QMetaObject::invokeMethod(recorder, "startRecording", Q_RETURN_ARG(bool, ok),
                              Q_ARG(QString, QString("theme-live")));
    if (!ok)
        return 9;
    int panelChanges = 0;
    QObject::connect(&runtime, &akrion::host::Runtime::panelsChanged, [&] { ++panelChanges; });
    auto settings = root->findChild<QObject *>("settingsDialog");
    auto demoToggle = visualFind(root->contentItem(), "demoToggle");
    if (!settings || !demoToggle)
        return 39;
    QMetaObject::invokeMethod(root, "openSettings");
    settle();
    auto selector = settings->findChild<QObject *>("languageSelector");
    if (!selector)
        return 40;
    for (int index : {2, 1, 2, 0}) {
        if (!QMetaObject::invokeMethod(selector, "activated", Q_ARG(int, index)))
            return 41;
        settle();
        const bool chinese = preferences.uiLanguage() == "zh-CN";
        if (preferences.language() != QStringList{"system", "zh-CN", "en"}.at(index) ||
            selector->property("currentIndex").toInt() != index ||
            settings->property("title") != (chinese ? "设置" : "Settings") ||
            demoToggle->property("text") != (chinese ? "停止演示" : "Stop demo")) {
            QTextStream(stderr) << "Language selection " << index << " returned "
                                << selector->property("currentIndex").toInt() << " "
                                << preferences.language() << " " << settings->property("title").toString()
                                << " " << demoToggle->property("text").toString() << Qt::endl;
            return 42;
        }
    }
    settings->setProperty("section", 2);
    settle();
    auto status = settings->findChild<QObject *>("backupStatus");
    auto createBackup = settings->findChild<QObject *>("createWorkbenchBackup");
    auto restoreBackup = settings->findChild<QObject *>("restoreWorkbenchBackup");
    auto confirmation = root->findChild<QObject *>("confirmWorkbenchBackup");
    if (!status || !createBackup || !restoreBackup || !confirmation || !createBackup->property("visible").toBool() ||
        !QMetaObject::invokeMethod(createBackup, "clicked") || preferences.backupTime().isEmpty())
        return 43;
    const auto savedStatus = status->property("text").toString();
    if (savedStatus != (preferences.uiLanguage() == "zh-CN" ? "备份已保存。" : "Backup saved."))
        return 45;
    preferences.setLanguage("en");
    if (!QMetaObject::invokeMethod(restoreBackup, "clicked") || !confirmation->property("visible").toBool() ||
        !QMetaObject::invokeMethod(confirmation, "accept") || preferences.language() != "system")
        return 44;
    if (status->property("text").toString() !=
        (preferences.uiLanguage() == "zh-CN" ? "已恢复工作台设置。" : "Workbench settings restored."))
        return 46;
    QMetaObject::invokeMethod(settings, "close");
    for (auto mode : QStringList{"dark", "light", "system"}) {
        preferences.setThemeMode(mode);
        preferences.setValue("selectedTool", "akrion.records/recording");
        preferences.setValue("sidebarOpen", false);
        settle();
        preferences.setValue("sidebarOpen", true);
        preferences.setValue("selectedTool", "akrion.algorithms/demo");
        settle();
        if (!source->property("running").toBool() || !recorder->property("recording").toBool())
            return 10;
        for (auto it = panels.begin(); it != panels.end(); ++it)
            if (visualFind(root->contentItem(), "panel:" + it.key())
                    ->property("item")
                    .value<QObject *>() != it.value())
                return 11;
    }
    if (!runtime.uninstall("akrion.algorithms") || panelChanges != 0)
        return 12;
    QMetaObject::invokeMethod(root, "openSettings");
    settle();
    auto dialog = root->findChild<QObject *>("settingsDialog");
    if (!dialog || !dialog->property("visible").toBool())
        return 13;
    QKeyEvent escape(QEvent::KeyPress, Qt::Key_Escape, Qt::NoModifier);
    QCoreApplication::sendEvent(root, &escape);
    settle();
    QMetaObject::invokeMethod(dialog, "close");
    QMetaObject::invokeMethod(root, "openPlugins");
    settle();
    auto plugins = root->findChild<QObject *>("pluginsDialog");
    if (!plugins || !plugins->property("visible").toBool())
        return 14;
    QMetaObject::invokeMethod(plugins, "close");
    auto plot = panels.value("akrion.waveform/plot");
    preferences.setValue("akrion.waveform/plot/channelsOpen", false);
    preferences.setValue("sidebarWidth", 310);
    settle();
    if (plot->property("channelsOpen").toBool())
        return 15;
    preferences.resetLayout();
    settle();
    if (!plot->property("channelsOpen").toBool() || !root->property("sidebarOpen").toBool())
        return 16;
    // Selection and pause are presentation actions; the source keeps running.
    wave->setProperty("paused", true);
    wave->setProperty("timeAxis", "host");
    QMetaObject::invokeMethod(wave, "setChannelVisible", Q_ARG(QString, QString("noise")),
                              Q_ARG(bool, false));
    QMetaObject::invokeMethod(wave, "zoomAt", Q_ARG(double, 0.5), Q_ARG(double, 1.25));
    QMetaObject::invokeMethod(wave, "setCursorPosition", Q_ARG(double, 0.9));
    settle();
    if (!source->property("running").toBool() || wave->property("totalFrames").toULongLong() < 20)
        return 17;
    root->resize(640, 400);
    settle();
    if (!plot->property("narrow").toBool())
        return 20;
    QMetaObject::invokeMethod(plot, "openChannels");
    settle();
    auto drawer = plot->findChild<QObject *>("channelDrawer");
    if (!drawer || !drawer->property("visible").toBool())
        return 21;
    if (!qEnvironmentVariable("AKRION_DRAWER_SCREENSHOT").isEmpty())
        if (!root->grabWindow().save(qEnvironmentVariable("AKRION_DRAWER_SCREENSHOT")))
            return 22;
    QMetaObject::invokeMethod(drawer, "close");
    settle();
    QMetaObject::invokeMethod(root, "openSettings");
    settle();
    if (dialog->property("height").toReal() > root->height() - 24)
        return 23;
    QKeyEvent tab(QEvent::KeyPress, Qt::Key_Tab, Qt::NoModifier);
    QCoreApplication::sendEvent(root, &tab);
    settle();
    if (!root->activeFocusItem())
        return 24;
    QMetaObject::invokeMethod(dialog, "close");
    QMetaObject::invokeMethod(source, "stop");
    if (recorder->property("recording").toBool())
        return 18;
    if (warnings)
        return 19;
    if (!(root->flags() & Qt::FramelessWindowHint))
        return 25;
#ifdef Q_OS_WIN
    if (QGuiApplication::platformName() == "windows") {
        const auto hwnd = reinterpret_cast<HWND>(root->winId());
        RECT client{}, outer{};
        GetClientRect(hwnd, &client);
        GetWindowRect(hwnd, &outer);
        if (outer.bottom - outer.top != client.bottom || outer.right - outer.left != client.right)
            return 32;
        if (SendMessageW(hwnd, WM_NCHITTEST, 0, MAKELPARAM(outer.left + 1, outer.top + 1)) !=
            HTTOPLEFT)
            return 33;
        if (SendMessageW(hwnd, WM_NCHITTEST, 0, MAKELPARAM(outer.right - 1, outer.bottom - 1)) !=
            HTBOTTOMRIGHT)
            return 34;
    }
#endif
    for (auto name : {"windowMinimize", "windowMaximize", "windowClose"}) {
        auto button = visualFind(root->contentItem(), name);
        if (!button || button->width() < 40 || button->height() < 40)
            return 26;
        const auto pos = button->mapToScene(QPointF{});
        if (pos.x() < 0 || pos.x() + button->width() > root->width() + 1)
            return 27;
    }
    auto maximize = visualFind(root->contentItem(), "windowMaximize");
    maximize->forceActiveFocus();
    QKeyEvent spaceDown(QEvent::KeyPress, Qt::Key_Space, Qt::NoModifier);
    QKeyEvent spaceUp(QEvent::KeyRelease, Qt::Key_Space, Qt::NoModifier);
    QCoreApplication::sendEvent(root, &spaceDown);
    QCoreApplication::sendEvent(root, &spaceUp);
    settle(150);
    if (root->visibility() != QWindow::Maximized)
        return 28;
#ifdef Q_OS_WIN
    if (QGuiApplication::platformName() == "windows") {
        const auto hwnd = reinterpret_cast<HWND>(root->winId());
        RECT client{};
        GetClientRect(hwnd, &client);
        POINT origin{};
        ClientToScreen(hwnd, &origin);
        MONITORINFO monitor{sizeof(MONITORINFO)};
        GetMonitorInfoW(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST), &monitor);
        if (origin.x != monitor.rcWork.left || origin.y != monitor.rcWork.top ||
            client.right != monitor.rcWork.right - monitor.rcWork.left ||
            client.bottom != monitor.rcWork.bottom - monitor.rcWork.top)
            return 35;
    }
#endif
    QMetaObject::invokeMethod(maximize, "clicked");
    settle(150);
    if (root->visibility() != QWindow::Windowed)
        return 29;
    auto minimize = visualFind(root->contentItem(), "windowMinimize");
    QMetaObject::invokeMethod(minimize, "clicked");
    settle(150);
    if (root->visibility() != QWindow::Minimized)
        return 30;
    root->showNormal();
    settle();
    if (warnings)
        return 31;
#ifdef Q_OS_WIN
    if (QGuiApplication::platformName() == "windows") {
        auto area = visualFind(root->contentItem(), "titleDragArea");
        const auto pt = area->mapToScene(QPointF(area->width() / 2, area->height() / 2));
        POINT screenPoint{qRound(pt.x() * root->devicePixelRatio()),
                          qRound(pt.y() * root->devicePixelRatio())};
        const auto hwnd = reinterpret_cast<HWND>(root->winId());
        ClientToScreen(hwnd, &screenPoint);
        auto position = MAKELPARAM(screenPoint.x, screenPoint.y);
        if (SendMessageW(hwnd, WM_NCHITTEST, 0, position) != HTCAPTION)
            return 37;
        SendMessageW(hwnd, WM_NCLBUTTONDBLCLK, HTCAPTION, position);
        settle(150);
        if (!IsZoomed(hwnd))
            return 38;
        root->showNormal();
        settle();
    }
#endif
    QMetaObject::invokeMethod(visualFind(root->contentItem(), "windowClose"), "clicked");
    settle();
    if (root->isVisible())
        return 36;
    QTextStream(stdout) << "Stable panel instances, live themes, switching, folding, diagnostics, "
                           "dialogs and recording passed\n";
    return 0;
}
