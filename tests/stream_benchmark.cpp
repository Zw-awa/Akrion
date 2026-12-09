#include "core/frame_decoder.h"
#include "gui/appearance.h"
#include "gui/waveformcontroller.h"
#include "gui/windowframe.h"
#include "host/runtime.h"
#include <QElapsedTimer>
#include <QFile>
#include <QGuiApplication>
#include <QJsonDocument>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTemporaryDir>
#include <QTextStream>
#include <QTimer>
#ifdef Q_OS_WIN
// clang-format off: psapi.h requires the Windows type declarations first.
#include <windows.h>
#include <psapi.h>
// clang-format on
#endif
using namespace akrion;
int main(int argc, char **argv) {
    QQuickStyle::setStyle("Fusion");
    QGuiApplication app(argc, argv);
    qmlRegisterType<akrion::gui::WindowFrame>("Akrion.Window", 1, 0, "WindowFrame");
    const auto args = app.arguments();
    const bool gui = args.value(1) == "gui";
    const bool plugins = gui || args.value(1) == "plugins";
    QTemporaryDir home;
    qputenv("AKRION_TEST_QUIET", "1");
    std::unique_ptr<host::Runtime> runtime;
    std::unique_ptr<gui::WaveformController> direct;
    gui::WaveformController *wave = nullptr;
    if (plugins) {
        {
            host::Runtime setup(false, home.path(), host::Runtime::defaultBundles());
            if (!setup.initialize() ||
                !setup.install(QCoreApplication::applicationDirPath() + "/fixtures/test.fixture"))
                return 2;
        }
        runtime =
            std::make_unique<host::Runtime>(true, home.path(), host::Runtime::defaultBundles());
        if (!runtime->initialize())
            return 2;
        for (auto item : runtime->panels()) {
            auto map = item.toMap();
            auto object = map.value("controller").value<QObject *>();
            // This benchmark links an identical controller implementation for the
            // direct baseline; its staticMetaObject has a different DLL address.
            if (map.value("primary").toBool() && object &&
                object->inherits("akrion::gui::WaveformController"))
                wave = static_cast<gui::WaveformController *>(object);
        }
    } else {
        direct = std::make_unique<gui::WaveformController>();
        wave = direct.get();
    }
    if (!wave)
        return 3;
    gui::Appearance preferences(home.path());
    std::unique_ptr<QQmlApplicationEngine> engine;
    bool qmlErrors = false;
    int presented = 0;
    if (gui) {
        qmlRegisterSingletonInstance("Akrion.Ui", 1, 0, "Preferences", &preferences);
        engine = std::make_unique<QQmlApplicationEngine>();
        engine->addImportPath("qrc:/qt/qml");
        engine->rootContext()->setContextProperty("runtime", runtime.get());
        QObject::connect(engine.get(), &QQmlEngine::warnings,
                         [&](const QList<QQmlError> &) { qmlErrors = true; });
        engine->load(QUrl("qrc:/qml/qml/Shell.qml"));
        if (engine->rootObjects().isEmpty())
            return 8;
        auto window = qobject_cast<QQuickWindow *>(engine->rootObjects().first());
        QObject::connect(window, &QQuickWindow::frameSwapped, &app, [&] { ++presented; });
        QCoreApplication::processEvents();
    }
    QElapsedTimer clock;
    qint64 last = 0, maxGap = 0;
    int snapshots = 0;
    QTimer pulse;
    pulse.setTimerType(Qt::PreciseTimer);
    pulse.setInterval(16);
    QObject::connect(&pulse, &QTimer::timeout, [&] {
        qint64 now = clock.nsecsElapsed();
        maxGap = qMax(maxGap, now - last);
        last = now;
        wave->renderSnapshot(1000);
        ++snapshots;
    });
    clock.start();
    pulse.start();
    if (plugins) {
        if (runtime->execute({"fixture-benchmark", args.value(2)}))
            return 4;
    } else {
        QFile input(args.value(2));
        if (!input.open(QIODevice::ReadOnly))
            return 5;
        core::NdjsonFrameDecoder decoder;
        while (!input.atEnd()) {
            auto batch = decoder.feed(input.read(65536), 1000);
            if (!batch.errors.isEmpty())
                return 6;
            for (const auto &f : batch.frames) {
                gui::WaveformFrame frame;
                frame.deviceTimeUs = f.deviceTimeUs;
                frame.hostReceiveTimeUs = f.hostReceiveTimeUs.value_or(1000);
                frame.sequence = f.seq;
                frame.algorithmId = f.algoId;
                frame.algorithmEnabled = f.algoEnabled;
                for (auto it = f.values.begin(); it != f.values.end(); ++it) {
                    if (!wave->hasChannel(it.key()))
                        wave->defineChannel(it.key(), it.key(), {}, "other", {});
                    frame.values.append({it.key(), it.value()});
                }
                wave->appendFrame(frame);
            }
            QCoreApplication::processEvents();
        }
        if (!decoder.finish().frames.isEmpty())
            return 7;
    }
    pulse.stop();
    const auto ns = clock.nsecsElapsed();
    qint64 peak = 0;
#ifdef Q_OS_WIN
    PROCESS_MEMORY_COUNTERS memory{};
    if (GetProcessMemoryInfo(GetCurrentProcess(), &memory, sizeof(memory)))
        peak = memory.PeakWorkingSetSize;
#endif
    if (qmlErrors)
        return 9;
    QJsonObject result{{"mode", gui       ? "gui"
                                : plugins ? "plugins"
                                          : "direct"},
                       {"frames", qint64(wave->totalFrames())},
                       {"buffered", wave->bufferedFrames()},
                       {"dropped_frames", qint64(wave->droppedFrames())},
                       {"elapsed_ms", ns / 1e6},
                       {"frames_per_second", wave->totalFrames() * 1e9 / ns},
                       {"peak_working_set_mib", peak / 1048576.0},
                       {"max_event_gap_ms", maxGap / 1e6},
                       {"snapshots", snapshots},
                       {"presented_frames", presented}};
    QTextStream(stdout) << QJsonDocument(result).toJson(QJsonDocument::Compact) << Qt::endl;
    return 0;
}
