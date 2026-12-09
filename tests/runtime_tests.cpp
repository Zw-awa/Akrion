#include "host/runtime.h"
#include <QCoreApplication>
#include <QTemporaryDir>
#include <QTextStream>
using akrion::host::Runtime;
int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    QTemporaryDir profile;
    auto defaults = Runtime::defaultBundles();
    Runtime first(false, profile.path(), defaults);
    if (!first.initialize())
        return 1;
    // A second process may start before either one edits the saved configuration.
    Runtime stale(false, profile.path(), defaults);
    if (!stale.initialize(true))
        return 2;
    if (!first.uninstall("akrion.algorithms"))
        return 3;
    if (!first.commands().contains("components"))
        return 4;
    if (stale.uninstall("akrion.records"))
        return 5;
    if (!stale.message().contains("another process"))
        return 6;
    first.shutdown();
    stale.shutdown();
    Runtime next(false, profile.path(), defaults);
    if (!next.initialize() || next.commands().contains("components") ||
        !next.commands().contains("replay"))
        return 7;
    next.shutdown();
    if (!next.commands().isEmpty() || !next.panels().isEmpty())
        return 8;
    if (!next.install(QCoreApplication::applicationDirPath() + "/fixtures/test.fixture"))
        return 9;
    qputenv("AKRION_TEST_PANELS", "1");
    Runtime panels(true, profile.path(), defaults);
    if (!panels.initialize() || !panels.commands().contains("fixture-ping"))
        return 10;
    int matches = 0;
    for (auto entry : panels.panels())
        if (entry.toMap().value("key") == "test.fixture/stable-panel")
            ++matches;
    if (matches != 1)
        return 11;
    panels.shutdown();
    if (!panels.panels().isEmpty())
        return 12;
    QTextStream(stdout) << "Pending changes, stale-write protection and shutdown cleanup passed\n";
    return 0;
}
