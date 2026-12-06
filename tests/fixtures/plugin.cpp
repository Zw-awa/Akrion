#include "plugin.h"
#include "algorithm_checks.h"
#include "serial_checks.h"
#include "ndjson_checks.h"
#include <QCoreApplication>
#include <QElapsedTimer>
#include <QFile>
#include <QJsonDocument>
#include <QTextStream>
using namespace akrion;
bool Fixture::start(sdk::Host &h, QString *error) {
    host = &h;
    host->addCommand("fixture-algorithm-check", [this](const QStringList &) {
        return checkAlgorithmSource(*host);
    });
    host->addCommand("fixture-serial-check", [this](const QStringList &) {
        return checkSerialSource(*host);
    });
    host->addCommand("fixture-ndjson-check", [this](const QStringList &) {
        return checkNdjsonStream(*host);
    });
    host->addCommand("fixture-ping", [](const QStringList &) {
        QTextStream(stdout) << "alive\n";
        return 0;
    });
    host->addService("test.fixture", this);
    if (h.gui() && qEnvironmentVariableIsSet("AKRION_TEST_PANELS")) {
        sdk::PanelDescriptor panel;
        panel.id = "stable-panel";
        panel.title = "可以翻译的标题";
        panel.url = QUrl("qrc:/test-panel.qml");
        panel.controller = this;
        if (!h.addPanel(panel) || h.addPanel(panel)) {
            *error = "Panel uniqueness failure";
            return false;
        }
        panel.id = "Title with spaces";
        if (h.addPanel(panel)) {
            *error = "Unstable panel ID accepted";
            return false;
        }
    }
    if (qEnvironmentVariableIsSet("AKRION_TEST_FAIL")) {
        *error = "Intentional startup failure";
        return false;
    }
    host->addCommand("fixture-stream", [this](const QStringList &args) {
        QString error;
        auto decoder = args.value(1, "akrion.ndjson");
        if (!host->beginStream(decoder, {}, &error))
            return 2;
        bool ok = host->ingest("1.5\n2.5\n", 1000, &error);
        host->endStream();
        QTextStream(stdout) << error;
        return ok ? 0 : 3;
    });
    host->addCommand("fixture-overload", [this](const QStringList &) {
        QString error;
        if (!host->beginStream("akrion.ndjson", {}, &error))
            return 2;
        bool ok = host->ingest(QByteArray(65537, 'x'), 1000, &error);
        host->endStream();
        QTextStream(stdout) << error << Qt::endl;
        return ok ? 0 : 3;
    });
    host->addCommand("fixture-benchmark", [this](const QStringList &args) {
        QFile input(args.value(1));
        QString error;
        if (!input.open(QIODevice::ReadOnly) || !host->beginStream("akrion.ndjson", {}, &error))
            return 2;
        bool ok = true;
        while (!input.atEnd()) {
            if (!host->ingest(input.read(65536), 1000, &error)) {
                ok = false;
                break;
            }
            QCoreApplication::processEvents();
        }
        host->endStream();
        if (!ok)
            QTextStream(stderr) << error;
        return ok ? 0 : 3;
    });
    host->onFrame([](const QJsonObject &f, QString *) {
        if (!qEnvironmentVariableIsSet("AKRION_TEST_QUIET"))
            QTextStream(stdout) << QJsonDocument(f).toJson(QJsonDocument::Compact) << Qt::endl;
        return true;
    });
    return true;
}
void Fixture::stop() {
    auto path = qEnvironmentVariable("AKRION_TEST_STOP_LOG");
    if (path.isEmpty())
        return;
    QFile f(path);
    if (f.open(QIODevice::Append))
        f.write("stopped\n");
}
