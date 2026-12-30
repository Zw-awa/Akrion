#include "host/cliresult.h"
#include "plugin.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QSerialPort>
#include <QSerialPortInfo>
#include <QTextStream>
using namespace akrion;
namespace {
class SerialSource final : public sdk::Source {
    QSerialPort port;

  public:
    bool open(const QJsonObject &config, QString *error) override {
        auto c = config.contains("serial") ? config.value("serial").toObject() : config;
        port.setPortName(c.value("port").toString(c.value("port_name").toString()));
        const int baud = c.value("baud_rate").toInt(c.value("baud").toInt(115200));
        const int bits = c.value("data_bits").toInt(8);
        const QString parity = c.value("parity").toString("none"),
                      stop = c.value("stop_bits").toString("one"),
                      flow = c.value("flow_control").toString("none");
        QMap<QString, QSerialPort::Parity> ps{{"none", QSerialPort::NoParity},
                                              {"even", QSerialPort::EvenParity},
                                              {"odd", QSerialPort::OddParity},
                                              {"space", QSerialPort::SpaceParity},
                                              {"mark", QSerialPort::MarkParity}};
        QMap<QString, QSerialPort::StopBits> ss{{"one", QSerialPort::OneStop},
                                                {"two", QSerialPort::TwoStop},
                                                {"one_and_half", QSerialPort::OneAndHalfStop}};
        QMap<QString, QSerialPort::FlowControl> fs{{"none", QSerialPort::NoFlowControl},
                                                   {"hardware", QSerialPort::HardwareControl},
                                                   {"software", QSerialPort::SoftwareControl}};
        if (baud <= 0 || bits < 5 || bits > 8 || !ps.contains(parity) || !ss.contains(stop) ||
            !fs.contains(flow)) {
            *error = QT_TRANSLATE_NOOP("Status", "Invalid serial settings");
            return false;
        }
        port.setBaudRate(baud);
        port.setDataBits(QSerialPort::DataBits(bits));
        port.setParity(ps[parity]);
        port.setStopBits(ss[stop]);
        port.setFlowControl(fs[flow]);
        port.setReadBufferSize(1024 * 1024);
        if (!port.open(QIODevice::ReadOnly)) {
            *error = port.errorString();
            return false;
        }
        return true;
    }
    sdk::ReadResult read(int timeout) override {
        if (port.bytesAvailable() >= 1024 * 1024)
            return {sdk::ReadStatus::Error,
                    {},
                    QT_TRANSLATE_NOOP("Status", "overload: serial buffer reached 1 MiB; capture stopped")};
        if (port.bytesAvailable() == 0)
            port.waitForReadyRead(timeout);
        if (port.bytesAvailable() >= 1024 * 1024)
            return {sdk::ReadStatus::Error,
                    {},
                    QT_TRANSLATE_NOOP("Status", "overload: serial buffer reached 1 MiB; capture stopped")};
        if (port.error() != QSerialPort::NoError && port.error() != QSerialPort::TimeoutError)
            return {sdk::ReadStatus::Error, {}, port.errorString()};
        auto b = port.read(65536);
        return {b.isEmpty() ? sdk::ReadStatus::Timeout : sdk::ReadStatus::Data, b, {}};
    }
    void close() override { port.close(); }
};
} // namespace
bool SerialPlugin::start(sdk::Host &host, QString *) {
    if (!host.addSource("akrion.serial", [] { return std::make_unique<SerialSource>(); }))
        return false;
    if (!host.addCommand("ports", [](const QStringList &args) {
            QJsonArray a;
            for (auto &p : QSerialPortInfo::availablePorts())
                a.append(QJsonObject{{"name", p.portName()}, {"description", p.description()}});
            if (args.contains("--headless"))
                return akrion::host::cliResult("ports", 0, a);
            QTextStream(stdout) << QJsonDocument(a).toJson();
            return 0;
        }))
        return false;
    if (host.gui()) {
        panel = std::make_unique<SourcePanel>(host, "akrion.serial");
        return host.addPanel({"connection", QT_TRANSLATE_NOOP("Panels", "Serial capture"), "plug", akrion::sdk::PanelLocation::Tool,
                              10, QUrl::fromLocalFile(host.packagePath() + "/Panel.qml"),
                              panel.get(), "running", QT_TRANSLATE_NOOP("Panels", "Online"), QT_TRANSLATE_NOOP("Panels", "Offline")});
    }
    return true;
}
