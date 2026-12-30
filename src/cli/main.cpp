#include "host/cliresult.h"
#include "host/runtime.h"
#include <QCoreApplication>
#include <QEventLoop>
#include <QFile>

using namespace akrion::host;
namespace {
int updateCommand(QStringList args) {
    args.removeAll("--json");
    const auto action = args.value(1, "check");
    const auto command = "update " + action;
    const bool download = action == "download";
    QMap<QString, QString> options{{"--channel", "stable"}};
    if (download) {
        options.insert("--format", {});
        options.insert("--directory", {});
    }
    if (!download && action != "check")
        return cliResult(command, 2, {}, "Expected update check or update download");
    for (int i = 2; i < args.size(); i += 2) {
        if (!options.contains(args[i]) || args.value(i + 1).isEmpty())
            return cliResult(command, 2, {}, "Invalid update option: " + args[i]);
        options[args[i]] = args[i + 1];
    }
    const auto channel = options.value("--channel");
    if ((channel != "preview" && channel != "stable") || (download && options.value("--format").isEmpty()))
        return cliResult(command, 2, {}, "Expected stable or preview and a download format for downloads");
    Updates updates;
    QEventLoop loop;
    QObject::connect(&updates, &Updates::finished, &loop, &QEventLoop::quit);
    updates.check(channel);
    if (updates.busy())
        loop.exec();
    if (download && updates.result().value("status") == "available") {
        updates.download(options.value("--format"), options.value("--directory"));
        if (updates.busy())
            loop.exec();
    }
    const auto result = updates.result();
    return cliResult(command, result.value("status") == "error" ? 3 : 0,
                     QJsonObject::fromVariantMap(result), result.value("error").toString());
}
} // namespace

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    app.setOrganizationName("Akrion");
    app.setApplicationName("akrion");
    app.setApplicationVersion(AKRION_VERSION);
    auto args = app.arguments().mid(1);
    const bool headless = args.value(0) == "--headless";
    if (headless)
        args.removeFirst();
    if (headless && args == QStringList{"--stdin"}) {
        QFile input;
        input.open(stdin, QIODevice::ReadOnly);
        const auto line = input.readLine(1024 * 1024 + 1);
        const auto values = QJsonDocument::fromJson(line).object().value("args").toArray();
        if (line.size() > 1024 * 1024 || values.isEmpty())
            return cliResult("stdin", 2, {}, "Expected one JSON line with a non-empty args array");
        args.clear();
        for (const auto &value : values) {
            if (!value.isString() || value.toString().contains(QChar::Null))
                return cliResult("stdin", 2, {}, "Expected string arguments");
            args.append(value.toString());
        }
    }
    const bool safe = args.removeAll("--safe") > 0;
    const auto command = args.value(0);
    if (command == "--version" || command == "version") {
        if (headless || args.contains("--json"))
            return cliResult("version", 0, QJsonObject{{"version", app.applicationVersion()}});
        QTextStream(stdout) << app.applicationVersion() << Qt::endl;
        return 0;
    }
    if (command == "update")
        return updateCommand(args);
    if (headless && (args.contains("--help") || args.contains("-h") || command == "help" || command.isEmpty()))
        args = {"commands"};
    if (headless && !args.contains("--json"))
        args << "--json";
    Runtime runtime(false, Runtime::defaultRoot(), Runtime::defaultBundles());
    if (!runtime.initialize(safe)) {
        if (args.contains("--json"))
            return cliResult(command, 3, {}, runtime.message());
        QTextStream(stderr) << runtime.message() << Qt::endl;
        return 3;
    }
    return runtime.execute(args, headless);
}
