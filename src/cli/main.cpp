#include "host/runtime.h"
#include <QCoreApplication>
#include <QTextStream>
int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    app.setOrganizationName("Akrion");
    app.setApplicationName("akrion");
    app.setApplicationVersion(AKRION_VERSION);
    auto args = app.arguments().mid(1);
    bool safe = args.removeAll("--safe") > 0;
    akrion::host::Runtime runtime(false, akrion::host::Runtime::defaultRoot(),
                                  akrion::host::Runtime::defaultBundles());
    if (!runtime.initialize(safe)) {
        QTextStream(stderr) << runtime.message() << Qt::endl;
        return 3;
    }
    return runtime.execute(args);
}
