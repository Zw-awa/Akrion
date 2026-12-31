#include "host/cliresult.h"
#include "plugin.h"
#include "core/component_pipeline.h"
#include <QElapsedTimer>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSet>
#include <QTextStream>
#include <QThread>
using namespace akrion;
namespace {
class DemoSource final : public sdk::Source {
    core::RunConfig config;
    std::unique_ptr<core::ComponentPipeline> pipeline;
    QElapsedTimer clock;
    quint64 sequence = 0;

  public:
    bool open(const QJsonObject &object, QString *error) override {
        config = {};
        if (object.contains("schema")) {
            if (!core::runConfigFromJson(object, &config, error))
                return false;
        } else {
            config.name = "gui-demo";
            config.deviceId = "demo-device";
            config.timing.algorithmPeriodUs = 1000;
            config.timing.emitPeriodUs = 10000;
            config.scenario = {
                {"input", QJsonObject{{"component", object.value("input").toString("step")}}},
                {"noise",
                 QJsonObject{{"component", object.value("noise").toString("gaussian")},
                             {"parameters", QJsonObject{{"amplitude", 0.02}, {"seed", 1}}}}},
                {"algorithm",
                 QJsonObject{{"component", object.value("algorithm").toString("p_control")}}}};
            core::AlgorithmDefinition algorithm;
            algorithm.id = 1;
            algorithm.displayName = object.value("algorithm").toString("p_control");
            algorithm.sourceReference = "builtin-demo";
            algorithm.revision = "0.3.0";
            algorithm.buildHash = "builtin";
            algorithm.license = "Apache-2.0";
            config.algorithms.append(algorithm);
            QSet<QString> channelKeys;
            auto registry = core::ComponentRegistry::withBuiltins();
            for (auto reference : {"input", "noise", "algorithm"}) {
                auto descriptor = registry.find(
                    config.scenario.value(reference).toObject().value("component").toString());
                if (!descriptor)
                    continue;
                for (size_t i = 0; i < descriptor->output_count; ++i) {
                    auto &output = descriptor->outputs[i];
                    QString key = QString::fromUtf8(output.key);
                    if (channelKeys.contains(key))
                        continue;
                    channelKeys.insert(key);
                    config.channels.append(
                        {key,
                         QString::fromUtf8(output.label),
                         QString::fromUtf8(output.unit),
                         core::channelRoleFromName(QString::fromUtf8(output.role))
                             .value_or(core::ChannelRole::Other),
                         {},
                         {}});
                }
            }
        }
        if (config.timing.emitPeriodUs < 100 || config.timing.algorithmPeriodUs == 0 ||
            config.timing.emitPeriodUs / config.timing.algorithmPeriodUs > 100000) {
            *error = "Demo timing exceeds supported processing budget";
            return false;
        }
        pipeline = std::make_unique<core::ComponentPipeline>(config);
        if (!pipeline->open(error))
            return false;
        sequence = 0;
        clock.start();
        return true;
    }
    sdk::ReadResult read(int timeout) override {
        const auto due = sequence * config.timing.emitPeriodUs;
        auto now = quint64(clock.nsecsElapsed() / 1000);
        if (now < due && timeout > 0) {
            QThread::usleep(qMin<quint64>(due - now, quint64(timeout) * 1000));
            now = quint64(clock.nsecsElapsed() / 1000);
        }
        if (now < due)
            return {};
        core::Frame frame;
        QString error;
        if (!pipeline->nextFrame(sequence++, &frame, &error))
            return {sdk::ReadStatus::Error, {}, error};
        auto object = core::toJson(frame);
        QJsonArray channels;
        for (auto descriptor : core::ComponentRegistry::withBuiltins().all())
            for (size_t i = 0; i < descriptor->output_count; ++i) {
                auto &output = descriptor->outputs[i];
                QString key = QString::fromUtf8(output.key);
                if (frame.values.contains(key))
                    channels.append(QJsonObject{{"key", key},
                                                {"label", output.label},
                                                {"unit", output.unit},
                                                {"role", output.role}});
            }
        object.insert("channels", channels);
        return {
            sdk::ReadStatus::Data, QJsonDocument(object).toJson(QJsonDocument::Compact) + '\n', {}};
    }
    void close() override { pipeline.reset(); }
    QJsonObject configuration() const override { return core::toJson(config); }
};
} // namespace
bool AlgorithmsPlugin::start(sdk::Host &host, QString *) {
    if (!host.addSource("akrion.demo", [] { return std::make_unique<DemoSource>(); }))
        return false;
    if (!host.addCommand("components", [](const QStringList &args) {
            QJsonArray a;
            for (auto d : core::ComponentRegistry::withBuiltins().all())
                a.append(QJsonObject{{"id", d->id}, {"name", d->name}, {"version", d->version}});
            if (args.contains("--headless"))
                return akrion::host::cliResult("components", 0, a);
            QTextStream(stdout) << QJsonDocument(a).toJson();
            return 0;
        }))
        return false;
    if (host.gui()) {
        panel = std::make_unique<SourcePanel>(host, "akrion.demo");
        return host.addPanel({"demo", QT_TRANSLATE_NOOP("Panels", "Algorithm demo"), "pulse", akrion::sdk::PanelLocation::Tool, 20,
                              QUrl::fromLocalFile(host.packagePath() + "/Panel.qml"), panel.get(),
                              "running", QT_TRANSLATE_NOOP("Panels", "Running"), QT_TRANSLATE_NOOP("Panels", "Idle")});
    }
    return true;
}
