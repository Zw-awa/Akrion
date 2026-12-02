#include "host/runtime.h"
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QTemporaryDir>
#include <QTextStream>
#include <stdexcept>

using akrion::host::Runtime;
namespace {
void check(bool condition, const char *message) {
    if (!condition)
        throw std::runtime_error(message);
}
QJsonObject readObject(const QString &path) {
    QFile file(path);
    check(file.open(QIODevice::ReadOnly), "Cannot read test JSON");
    return QJsonDocument::fromJson(file.readAll()).object();
}
void writeObject(const QString &path, const QJsonObject &object) {
    QFile file(path);
    check(file.open(QIODevice::WriteOnly | QIODevice::Truncate), "Cannot write test JSON");
    const auto bytes = QJsonDocument(object).toJson();
    check(file.write(bytes) == bytes.size(), "Incomplete test JSON write");
}
void lifecycle(const QString &package) {
    QTemporaryDir temp;
    check(temp.isValid(), "Temporary directory unavailable");
    const auto home = temp.path() + "/home";
    const auto empty = temp.path() + "/empty";
    Runtime first(false, home, empty);
    check(first.initialize() && first.plugins().isEmpty(), "Empty host must start");
    Runtime stale(false, home, empty);
    check(stale.initialize(true), "Safe host must start");
    check(first.install(package) && first.pending(), "Installation must queue a restart");
    check(first.commands().isEmpty(), "Installation must not activate in the current session");
    check(!first.install(package), "Duplicate installation must fail");
    check(!stale.install(package) && stale.message().contains("another process"),
          "Stale configuration must not overwrite a newer edit");
    first.shutdown();
    stale.shutdown();

    Runtime active(true, home, empty);
    check(active.initialize(), "Installed profile must start");
    check(active.commands().contains("fixture-ping") && active.execute({"fixture-ping"}) == 0,
          "Native command must run");
    check(active.panels().size() == 1 &&
              active.panels().first().toMap().value("key") == "test.fixture/stable-panel",
          "Panel IDs must be stable and unique");
    const auto sentinel = home + "/settings/test.fixture.json";
    check(QDir().mkpath(home + "/settings"), "Cannot prepare settings");
    writeObject(sentinel, {{"keep", true}});
    check(active.uninstall("test.fixture"), "Uninstall must succeed");
    check(active.commands().contains("fixture-ping") && active.panels().size() == 1,
          "Pending uninstall must retain live registrations");
    active.shutdown();
    check(active.commands().isEmpty() && active.panels().isEmpty(), "Shutdown must clear resources");
    Runtime removed(false, home, empty);
    check(removed.initialize() && removed.plugins().isEmpty(), "Uninstall must apply on restart");
    check(readObject(sentinel).value("keep").toBool(), "Uninstall must retain settings");
    check(removed.install(package), "Reinstallation must work");
    removed.shutdown();
    Runtime safe(false, home, empty);
    check(safe.initialize(true) && safe.commands().isEmpty(), "Safe mode must skip activation");
    check(safe.plugins().first().toMap().value("enabled").toBool(),
          "Safe mode must preserve enabled configuration");
    safe.shutdown();
    qputenv("AKRION_TEST_FAIL", "1");
    Runtime failed(true, home, empty);
    check(failed.initialize() && failed.commands().isEmpty() && failed.panels().isEmpty(),
          "Failed startup must roll back commands and panels");
    check(failed.plugins().first().toMap().value("error").toString().contains("Intentional"),
          "Startup failure must have a diagnostic");
    failed.shutdown();
    qunsetenv("AKRION_TEST_FAIL");
    Runtime recovered(false, home, empty);
    check(recovered.initialize() && recovered.execute({"fixture-ping"}) == 0,
          "Independent restart must recover after startup failure");
}
void manifests(const QString &package) {
    QTemporaryDir temp;
    const auto copy = temp.path() + "/package";
    check(QDir().mkpath(copy), "Cannot prepare test package");
    for (const auto &file : QDir(package).entryList(QDir::Files))
        check(QFile::copy(package + "/" + file, copy + "/" + file), "Cannot copy test package");
    const auto path = copy + "/plugin.json";
    const auto original = readObject(path);
    Runtime host(false, temp.path() + "/home", temp.path() + "/empty");
    check(host.initialize(), "Host must start for manifest checks");
    auto reject = [&](const QString &field, const QJsonValue &value, const QString &diagnostic) {
        auto manifest = original;
        manifest.insert(field, value);
        writeObject(path, manifest);
        check(!host.install(copy), "Invalid manifest must be rejected");
        check(host.message().contains(diagnostic), "Rejection must explain the failure");
        check(host.plugins().isEmpty(), "Rejected install must leave the profile unchanged");
    };
    reject("api", 1, "API 1 is incompatible with host API 2");
    reject("build", "wrong-build", "Incompatible");
    reject("platform", "wrong-platform", "Incompatible");
    reject("version", "not-semver", "invalid");
    reject("id", "test.wrong", "identity mismatch");
    reject("entry", "../outside.dll", "Invalid plugin entry");
    reject("requires", QJsonArray{"missing.plugin"}, "missing or disabled");
    reject("requires", QJsonArray{"test.fixture"}, "Dependency cycle");
    QFile corrupt(path);
    check(corrupt.open(QIODevice::WriteOnly | QIODevice::Truncate), "Cannot corrupt test manifest");
    corrupt.write("{invalid");
    corrupt.close();
    check(!host.install(copy) && host.message().contains("JSON object"),
          "Corrupt manifest must fail explicitly");
}
void defaults(const QString &package) {
    QTemporaryDir temp;
    const auto home = temp.path() + "/home";
    const auto bundles = QFileInfo(package).absolutePath();
    Runtime initial(false, home, bundles);
    check(initial.initialize() && initial.commands().contains("fixture-ping"),
          "First initialization must install bundled defaults");
    check(initial.uninstall("test.fixture"), "Default plugin must be removable");
    initial.shutdown();
    Runtime empty(false, home, bundles);
    check(empty.initialize() && empty.plugins().isEmpty(), "Removed defaults must not return");
    check(empty.restoreDefaults() && empty.commands().isEmpty(), "Explicit restore must wait for restart");
    empty.shutdown();
    Runtime restored(false, home, bundles);
    check(restored.initialize() && restored.commands().contains("fixture-ping"),
          "Explicit restoration must activate on restart");
    restored.shutdown();
    QFile state(home + "/state.json");
    check(state.open(QIODevice::WriteOnly | QIODevice::Truncate), "Cannot prepare corrupt state");
    state.write("{invalid");
    state.close();
    Runtime corrupt(false, home, bundles);
    check(!corrupt.initialize() && corrupt.message().contains("retained without overwrite"),
          "Corrupt configuration must not reset silently");
    check(state.open(QIODevice::ReadOnly) && state.readAll() == "{invalid",
          "Corrupt configuration must be retained");
}
} // namespace
int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    if (app.arguments().size() != 2)
        return 2;
    qunsetenv("AKRION_TEST_FAIL");
    qunsetenv("AKRION_TEST_STOP_LOG");
    qputenv("AKRION_TEST_PANELS", "1");
    try {
        const auto package = app.arguments().at(1);
        lifecycle(package);
        manifests(package);
        defaults(package);
    } catch (const std::exception &error) {
        QTextStream(stderr) << error.what() << Qt::endl;
        return 1;
    }
    QTextStream(stdout) << "Host lifecycle, package validation and recovery passed\n";
    return 0;
}
