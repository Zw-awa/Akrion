#include "host/runtime.h"
#include <QAbstractItemModel>
#include <QEventLoop>
#include <QGuiApplication>
#include <QTemporaryDir>
#include <QTextStream>
#include <QTimer>
int main(int argc, char **argv) {
    QGuiApplication app(argc, argv);
    QTemporaryDir home;
    qputenv("AKRION_STORE", (home.path() + "/runs").toUtf8());
    akrion::host::Runtime runtime(true, home.path(), akrion::host::Runtime::defaultBundles());
    if (!runtime.initialize())
        return 1;
    QObject *source = nullptr, *recorder = nullptr, *wave = nullptr;
    for (auto item : runtime.panels()) {
        auto panel = item.toMap();
        auto object = panel.value("controller").value<QObject *>();
        if (panel.value("key") == QStringLiteral("akrion.algorithms/demo"))
            source = object;
        if (panel.value("key") == QStringLiteral("akrion.records/recording"))
            recorder = object;
        if (panel.value("primary").toBool())
            wave = object;
    }
    if (!source || !recorder || !wave)
        return 2;
    bool ok = false;
    QVariantMap config{{"input", "sine"}, {"noise", "none"}, {"algorithm", "passthrough"}};
    if (!QMetaObject::invokeMethod(source, "start", Q_RETURN_ARG(bool, ok),
                                   Q_ARG(QVariantMap, config),
                                   Q_ARG(QString, QString("akrion.ndjson"))) ||
        !ok)
        return 3;
    if (!QMetaObject::invokeMethod(recorder, "startRecording", Q_RETURN_ARG(bool, ok),
                                   Q_ARG(QString, QString("gui-test"))) ||
        !ok)
        return 4;
    if (!runtime.uninstall("akrion.algorithms") || !source->property("running").toBool())
        return 5;
    QEventLoop loop;
    QTimer::singleShot(250, &loop, &QEventLoop::quit);
    loop.exec();
    if (wave->property("totalFrames").toULongLong() < 10 ||
        wave->property("channelCount").toInt() != 4) {
        QTextStream(stderr) << "frames=" << wave->property("totalFrames").toULongLong()
                            << " channels=" << wave->property("channelCount").toInt();
        return 6;
    }
    if (!QMetaObject::invokeMethod(source, "stop") || recorder->property("recording").toBool())
        return 7;
    auto channels = wave->property("channelModel").value<QAbstractItemModel *>();
    if (!channels)
        return 11;
    QStringList keys;
    for (int row = 0; row < channels->rowCount(); ++row)
        keys << channels->data(channels->index(row, 0), Qt::UserRole + 1).toString();
    for (const auto &key : QStringList{"target", "actual", "noise", "filtered"})
        if (!keys.contains(key))
            return 12;
    if (keys.contains("control") || keys.contains("error"))
        return 13;
    auto history = recorder->property("history").toList();
    if (history.size() != 1 || history[0].toMap().value("frames").toInt() < 10)
        return 8;
    auto id = history[0].toMap().value("id").toString();
    if (!QMetaObject::invokeMethod(recorder, "replay", Q_RETURN_ARG(bool, ok),
                                   Q_ARG(QString, id)) ||
        !ok)
        return 9;
    if (wave->property("channelCount").toInt() != 4)
        return 10;
    QTextStream(stdout)
        << "GUI acquisition, pending removal, dynamic channels, recording and replay passed\n";
    return 0;
}
