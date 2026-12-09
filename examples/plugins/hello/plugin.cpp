#include "plugin.h"
#include <QTextStream>
#include <cmath>
using namespace akrion::sdk;
namespace {
class ScalarDecoder final : public Decoder {
    QByteArray pending;
    quint64 sequence = 0;
    bool discarding = false;

  public:
    DecodeResult feed(const QByteArray &bytes, quint64 time) override {
        DecodeResult result;
        for (char c : bytes) {
            if (c == '\n') {
                if (!discarding) {
                    bool ok = false;
                    auto value = pending.trimmed().toDouble(&ok);
                    if (ok && std::isfinite(value))
                        result.frames.append({{"device_time_us", qint64(sequence * 1000)},
                                              {"host_receive_time_us", qint64(time)},
                                              {"seq", qint64(sequence++)},
                                              {"values", QJsonObject{{"signal", value}}}});
                    else
                        result.events.append({{"type", "parse_error"},
                                              {"message", "Expected one finite number per line"}});
                }
                pending.clear();
                discarding = false;
            } else if (!discarding) {
                pending.append(c);
                if (pending.size() > 256) {
                    pending.clear();
                    discarding = true;
                    result.events.append(
                        {{"type", "parse_error"}, {"message", "Scalar line exceeds 256 bytes"}});
                }
            }
        }
        return result;
    }
    DecodeResult finish(quint64) override {
        DecodeResult r;
        if (!pending.isEmpty())
            r.events.append({{"type", "parse_error"}, {"message", "Truncated scalar line"}});
        pending.clear();
        return r;
    }
};
} // namespace
bool Hello::start(Host &host, QString *) {
    if (!host.addCommand("hello", [&host](const QStringList &) {
            auto settings = host.settings();
            int visits = settings.value("visits").toInt() + 1;
            settings.insert("visits", visits);
            QString error;
            if (!host.saveSettings(settings, &error)) {
                QTextStream(stderr) << error << Qt::endl;
                return 3;
            }
            QTextStream(stdout) << "Hello from an independent plugin! visits=" << visits
                                << Qt::endl;
            return 0;
        }))
        return false;
    if (!host.addDecoder("example.scalar", [] { return std::make_unique<ScalarDecoder>(); }))
        return false;
    return !host.gui() ||
           host.addPanel({"hello", "Hello", "grid", PanelLocation::Main, 100,
                          QUrl::fromLocalFile(host.packagePath() + "/Panel.qml"), this});
}
