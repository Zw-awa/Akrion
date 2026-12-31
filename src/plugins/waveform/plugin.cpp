#include "plugin.h"
#include "gui/waveformview.h"
#include <QJsonArray>
#include <QtQml>
using namespace akrion;
bool WaveformPlugin::start(sdk::Host &host, QString *) {
    if (!host.gui())
        return true;
    qmlRegisterType<gui::WaveformView>("Akrion", 1, 0, "WaveformView");
    qmlRegisterUncreatableType<gui::WaveformController>("Akrion", 1, 0, "WaveformController",
                                                        "Provided by the waveform plugin");
    controller = std::make_unique<gui::WaveformController>();
    host.onFrame([this](const QJsonObject &f, QString *) {
        for (const auto &value : f.value("channels").toArray()) {
            auto channel = value.toObject();
            auto key = channel.value("key").toString();
            if (!channelMetadata.contains(key))
                channelMetadata.insert(key, channel);
        }
        gui::WaveformFrame frame;
        frame.deviceTimeUs = f.value("device_time_us").toInteger();
        frame.hostReceiveTimeUs = f.value("host_receive_time_us").toInteger();
        frame.sequence = quint64(f.value("seq").toInteger());
        frame.algorithmId = f.value("algo_id").toInt();
        frame.algorithmEnabled = f.value("algo_enabled").toBool(true);
        const auto values = f.value("values").toObject();
        for (auto it = values.begin(); it != values.end(); ++it) {
            if (!controller->hasChannel(it.key())) {
                const auto channel = channelMetadata.value(it.key());
                controller->defineChannel(
                    it.key(), channel.value("label").toString(it.key()),
                    channel.value("unit").toString(), channel.value("role").toString("other"),
                    channel.value("description").toString("Discovered from stream"), {},
                    channel.value("color").toString());
            }
            frame.values.append({it.key(), it.value().toDouble()});
        }
        controller->appendFrame(frame);
        return true;
    });
    host.onEvent([this](const QJsonObject &e) {
        if (e.value("type") == "stream_started") {
            controller->resetChannels();
            channelMetadata.clear();
            for (const auto &value : e.value("config").toObject().value("channels").toArray()) {
                auto channel = value.toObject();
                channelMetadata.insert(channel.value("key").toString(), channel);
            }
            return;
        }
        gui::WaveformEvent event;
        event.type = e.value("type").toString();
        event.label = e.value("message").toString();
        event.deviceTimeUs = e.value("device_time_us").toInteger();
        event.hostReceiveTimeUs = e.value("host_time_us").toInteger();
        event.severity = e.value("severity") == "error" ? 2 : 0;
        controller->appendEvent(event);
    });
    return host.addPanel({"plot", QT_TRANSLATE_NOOP("Panels", "Waveform"), "wave", akrion::sdk::PanelLocation::Main, 10,
                          QUrl::fromLocalFile(host.packagePath() + "/Panel.qml"), controller.get(),
                          "", "", ""});
}
