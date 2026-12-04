#include "host/runtime.h"
#include <QCoreApplication>
#include <QTemporaryDir>
#include <QTextStream>

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    if (app.arguments().size() != 3)
        return 1;
    QTemporaryDir home;
    if (!home.isValid())
        return 2;
    qunsetenv("AKRION_TEST_FAIL");
    qunsetenv("AKRION_TEST_STOP_LOG");
    qputenv("AKRION_TEST_QUIET", "1");
    const auto empty = home.path() + "/no-defaults";
    {
        akrion::host::Runtime host(false, home.path(), empty);
        if (!host.initialize() || !host.install(app.arguments().at(1)) ||
            !host.install(app.arguments().at(2))) {
            QTextStream(stderr) << host.message() << Qt::endl;
            return 3;
        }
    }
    {
        akrion::host::Runtime host(false, home.path(), empty);
        if (!host.initialize() || host.execute({"doctor"}) != 0 ||
            host.execute({"fixture-ndjson-check"}) != 0)
            return 4;
        if (!host.uninstall("akrion.ndjson") || host.execute({"fixture-overload"}) != 3)
            return 5; // Pending uninstall retains the decoder and its input limit.
    }
    {
        akrion::host::Runtime host(false, home.path(), empty);
        if (!host.initialize() || host.execute({"fixture-ping"}) != 0 ||
            host.execute({"fixture-stream"}) != 2)
            return 6; // Independent plugin survives; removed decoder is unavailable.
    }
    QTextStream(stdout) << "NDJSON native loading, stream decoding, diagnostics and removal passed\n";
    return 0;
}
