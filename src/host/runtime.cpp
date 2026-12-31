#include "runtime.h"
#include "cliresult.h"
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QVersionNumber>
#include <QDateTime>
#include <QDir>
#include <QDirIterator>
#include <QElapsedTimer>
#include <QFile>
#include <QJsonDocument>
#include <QLockFile>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>
#include <QTextStream>
#include <QUuid>
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace akrion::host {
namespace {
bool writeJson(const QString &path, const QJsonObject &value, QString *error) {
    QSaveFile file(path);
    auto bytes = QJsonDocument(value).toJson();
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit()) {
        if (error)
            *error = file.errorString();
        return false;
    }
    return true;
}
bool readJson(const QString &path, QJsonObject *value, QString *error) {
    QFile file(path);
    QJsonParseError parse;
    if (!file.open(QIODevice::ReadOnly)) {
        *error = file.errorString();
        return false;
    }
    auto doc = QJsonDocument::fromJson(file.readAll(), &parse);
    if (parse.error != QJsonParseError::NoError || !doc.isObject()) {
        *error = "Expected a JSON object: " + path;
        return false;
    }
    *value = doc.object();
    return true;
}
QStringList strings(const QJsonArray &a) {
    QStringList out;
    for (auto v : a)
        out << v.toString();
    return out;
}
// Include QML and binary changes between builds with the same numeric version.
QString packageDigest(const QString &path) {
    QDirIterator files(path, QDir::Files | QDir::Hidden, QDirIterator::Subdirectories);
    QStringList names;
    while (files.hasNext())
        names.append(QDir(path).relativeFilePath(files.next()));
    names.sort();
    QCryptographicHash hash(QCryptographicHash::Sha256);
    for (const auto &name : names) {
        QFile file(path + "/" + name);
        if (!file.open(QIODevice::ReadOnly))
            return {};
        hash.addData(name.toUtf8());
        hash.addData(QByteArray(1, '\0'));
        hash.addData(QByteArray::number(file.size()));
        hash.addData(QByteArray(1, '\0'));
        if (!hash.addData(&file))
            return {};
    }
    return QString::fromLatin1(hash.result().toHex());
}
bool legacyBundle(const QString &root, const QString &path, const QJsonObject &old,
                  const QJsonObject &bundle) {
    const auto id = bundle.value("id").toString();
    const QFileInfo dir(path);
    const auto entry = old.value("entry").toString();
    if (!id.startsWith("akrion.") || old.value("id") != id || old.value("name") != bundle.value("name") ||
        entry != bundle.value("entry").toString() || dir.isSymLink() ||
        dir.absolutePath() != QDir(root + "/packages").absolutePath() ||
        !dir.fileName().startsWith(id + "-") || QUuid(dir.fileName().mid(id.size() + 1)).isNull())
        return false;
    const auto metadata = QPluginLoader(path + "/" + entry).metaData();
    return metadata.value("MetaData").toObject().value("id") == id;
}
} // namespace
class Context final : public sdk::Host {
    Runtime &r;
    QString id;

  public:
    Context(Runtime &runtime, QString owner) : r(runtime), id(std::move(owner)) {}
    bool gui() const override { return r.m_gui; }
    QString packagePath() const override { return r.m_entries.at(id)->path; }
    QJsonObject settings() const override {
        QJsonObject o;
        QString e;
        readJson(r.m_root + "/settings/" + id + ".json", &o, &e);
        return o;
    }
    bool saveSettings(const QJsonObject &o, QString *e) override {
        QDir().mkpath(r.m_root + "/settings");
        return writeJson(r.m_root + "/settings/" + id + ".json", o, e);
    }
    bool addCommand(const QString &n, sdk::Command f) override {
        if (QStringList{"plugins", "doctor", "help", "update", "commands"}.contains(n))
            return false;
        return r.m_commands.emplace(n, Runtime::Owned<sdk::Command>{id, std::move(f)}).second;
    }
    bool addPanel(const sdk::PanelDescriptor &panel) override {
        static const QRegularExpression pattern("^[a-z][a-z0-9.-]*$");
        const QString key = id + "/" + panel.id;
        if (!gui() || !pattern.match(panel.id).hasMatch() || panel.title.isEmpty() ||
            !panel.url.isValid() || !panel.controller)
            return false;
        for (const auto &item : r.m_panels)
            if (item.value.value("key").toString() == key)
                return false;
        r.m_panels.push_back({id,
                              {{"key", key},
                               {"id", panel.id},
                               {"pluginId", id},
                               {"title", panel.title},
                               {"icon", panel.icon},
                               {"order", panel.order},
                               {"url", panel.url},
                               {"primary", panel.location == sdk::PanelLocation::Main},
                               {"activityProperty", panel.activityProperty},
                               {"activeLabel", panel.activeLabel},
                               {"idleLabel", panel.idleLabel},
                               {"controller", QVariant::fromValue(panel.controller)}}});
        return true;
    }
    bool addService(const QString &n, QObject *o) override {
        return o && r.m_services.emplace(n, Runtime::Owned<QObject *>{id, o}).second;
    }
    QObject *service(const QString &n) const override {
        auto i = r.m_services.find(n);
        return i == r.m_services.end() ? nullptr : i->second.value;
    }
    bool addDecoder(const QString &n, std::function<std::unique_ptr<sdk::Decoder>()> f) override {
        return r.m_decoders.emplace(n, Runtime::Owned<decltype(f)>{id, std::move(f)}).second;
    }
    bool addSource(const QString &n, std::function<std::unique_ptr<sdk::Source>()> f) override {
        return r.m_sources.emplace(n, Runtime::Owned<decltype(f)>{id, std::move(f)}).second;
    }
    QStringList sources() const override {
        QStringList a;
        for (auto &[n, v] : r.m_sources)
            a << n;
        return a;
    }
    QStringList decoders() const override {
        QStringList a;
        for (auto &[n, v] : r.m_decoders)
            a << n;
        return a;
    }
    std::unique_ptr<sdk::Source> createSource(const QString &n) override {
        auto i = r.m_sources.find(n);
        return i == r.m_sources.end() ? nullptr : i->second.value();
    }
    void onRaw(sdk::RawSink f) override { r.m_raw.push_back({id, std::move(f)}); }
    void onFrame(sdk::FrameSink f) override { r.m_frames.push_back({id, std::move(f)}); }
    void onEvent(sdk::EventSink f) override { r.m_events.push_back({id, std::move(f)}); }
    bool beginStream(const QString &decoder, const QJsonObject &config, QString *error) override {
        if (!r.m_streamOwner.isEmpty()) {
            *error = QT_TRANSLATE_NOOP("Status", "Another stream is already active");
            return false;
        }
        if (!decoder.isEmpty()) {
            auto i = r.m_decoders.find(decoder);
            if (i == r.m_decoders.end()) {
                *error = "Decoder unavailable: " + decoder;
                return false;
            }
            r.m_decoder = i->second.value();
            if (!r.m_decoder) {
                *error = "Decoder factory returned null";
                return false;
            }
        }
        r.m_streamOwner = id;
        r.event({{"type", "stream_started"}, {"config", config}});
        return true;
    }
    bool ingest(const QByteArray &bytes, quint64 time, QString *error) override {
        if (r.m_streamOwner != id || !r.m_decoder) {
            *error = "No owned decoded stream";
            return false;
        }
        // No asynchronous queue: storage applies backpressure. Individual input
        // chunks and decode batches are bounded. Sources must honour this limit.
        if (bytes.size() > 65536) {
            *error = "overload: input chunk exceeds 64 KiB";
            diagnostic("overload", *error);
            return false;
        }
        QElapsedTimer elapsed;
        elapsed.start();
        for (auto &sink : r.m_raw)
            if (!sink.value(bytes, time, error))
                return false;
        auto batch = r.m_decoder->feed(bytes, time);
        for (auto &e : batch.events)
            r.event(e);
        if (batch.frames.size() > 65536) {
            *error = "overload: decoder batch exceeds frame limit";
            diagnostic("overload", *error);
            return false;
        }
        for (auto &f : batch.frames)
            if (!r.publish(f, error))
                return false;
        if (elapsed.elapsed() > 100)
            diagnostic("slow_consumer", "Processing exceeded 100 ms; source is backpressured");
        return true;
    }
    bool emitFrame(const QJsonObject &f, QString *e) override {
        if (r.m_streamOwner != id) {
            *e = "No owned stream";
            return false;
        }
        return r.publish(f, e);
    }
    void emitEvent(const QJsonObject &e) override {
        if (r.m_streamOwner == id)
            r.event(e);
    }
    void endStream() override {
        if (r.m_streamOwner != id)
            return;
        if (r.m_decoder) {
            auto batch = r.m_decoder->finish(
                static_cast<quint64>(QDateTime::currentMSecsSinceEpoch()) * 1000);
            for (auto &e : batch.events)
                r.event(e);
            QString error;
            for (auto &f : batch.frames)
                if (!r.publish(f, &error))
                    diagnostic("sink_error", error);
        }
        r.m_decoder.reset();
        r.m_streamOwner.clear();
        r.event({{"type", "stream_ended"}});
    }
    void diagnostic(const QString &code, const QString &message) override {
        r.m_message = code + ": " + message;
        r.event({{"type", code}, {"message", message}});
        emit r.changed();
    }
};
Runtime::Runtime(bool gui, QString root, QString defaults, QObject *parent)
    : QObject(parent), m_gui(gui), m_root(std::move(root)), m_defaults(std::move(defaults)) {}
Runtime::~Runtime() { shutdown(); }
QString Runtime::platform() { return QStringLiteral(AKRION_PLATFORM); }
QString Runtime::buildId() { return QStringLiteral(AKRION_BUILD_ID); }
QString Runtime::defaultRoot() {
    auto e = qEnvironmentVariable("AKRION_HOME");
    return e.isEmpty() ? QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation) +
                             "/plugins-v1"
                       : e;
}
QString Runtime::defaultBundles() {
    auto e = qEnvironmentVariable("AKRION_BUNDLES");
    return e.isEmpty() ? QCoreApplication::applicationDirPath() + "/bundled" : e;
}
bool Runtime::fail(const QString &e) {
    m_message = e;
    emit changed();
    return false;
}
bool Runtime::readManifest(const QString &path, QJsonObject *o, QString *error) const {
    if (!readJson(path + "/plugin.json", o, error))
        return false;
    static QRegularExpression id("^[a-z][a-z0-9]*(?:[.-][a-z0-9]+)*$");
    static QRegularExpression version("^[0-9]+\\.[0-9]+\\.[0-9]+$");
    const auto entry = o->value("entry").toString();
    if (o->value("api").toInt() != sdk::apiVersion) {
        *error = QString("Plugin API %1 is incompatible with host API %2; rebuild this plugin")
                     .arg(o->value("api").toInt())
                     .arg(sdk::apiVersion);
        return false;
    }
    if (!id.match(o->value("id").toString()).hasMatch() ||
        !version.match(o->value("version").toString()).hasMatch() ||
        o->value("api").toInt() != sdk::apiVersion ||
        o->value("platform").toString() != platform() ||
        o->value("build").toString() != buildId()) {
        *error = "Incompatible or invalid plugin manifest: " + path;
        return false;
    }
    if (entry.isEmpty() || QFileInfo(entry).fileName() != entry || entry.contains('\\') ||
        entry == "." || entry == ".." || !QFileInfo::exists(path + "/" + entry) ||
        QFileInfo(path + "/" + entry).isSymLink()) {
        *error = QT_TRANSLATE_NOOP("Status", "Invalid plugin entry");
        return false;
    }
    if (!o->value("requires").isArray()) {
        *error = "requires must be an array";
        return false;
    }
    QSet<QString> seen;
    for (auto d : o->value("requires").toArray()) {
        if (!d.isString() || !id.match(d.toString()).hasMatch() || seen.contains(d.toString())) {
            *error = QT_TRANSLATE_NOOP("Status", "Invalid dependency list");
            return false;
        }
        seen.insert(d.toString());
    }
    // Read embedded metadata without executing native code.
    QPluginLoader probe(path + "/" + entry);
    if (probe.metaData().value("IID").toString() != QStringLiteral(AKRION_PLUGIN_IID) ||
        probe.metaData().value("MetaData").toObject().value("id") != o->value("id")) {
        *error = QT_TRANSLATE_NOOP("Status", "Plugin binary identity mismatch");
        return false;
    }
    return true;
}
bool Runtime::saveState() {
    QLockFile lock(m_root + "/state.lock");
    QString error;
    QJsonObject disk;
    if (!m_initializing) {
        if (!lock.tryLock(1000)) {
            m_state = m_savedState;
            return fail(QT_TRANSLATE_NOOP("Status", "Plugin configuration is busy"));
        }
        if (!readJson(m_root + "/state.json", &disk, &error) || disk != m_savedState) {
            m_state = m_savedState;
            return fail(QT_TRANSLATE_NOOP("Status", "Configuration changed in another process; restart before editing again"));
        }
    }
    if (!writeJson(m_root + "/state.json", m_state, &error)) {
        m_state = m_savedState;
        return fail(error);
    }
    m_savedState = m_state;
    m_pending = true;
    emit changed();
    return true;
}
bool Runtime::copyPackage(const QString &source, QString *destination, QString *error) {
    QJsonObject manifest;
    if (!readManifest(source, &manifest, error))
        return false;
    const QString dest = m_root + "/packages/" + manifest.value("id").toString() + "-" +
                         QUuid::createUuid().toString(QUuid::WithoutBraces);
    if (!QDir().mkpath(dest)) {
        *error = QT_TRANSLATE_NOOP("Status", "Cannot create plugin package directory");
        return false;
    }
    QDirIterator it(source, QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot | QDir::Hidden,
                    QDirIterator::Subdirectories);
    qint64 total = 0;
    int count = 0;
    while (it.hasNext()) {
        auto from = it.next();
        auto info = it.fileInfo();
        QString rel = QDir(source).relativeFilePath(from);
        if (info.isSymLink() || ++count > 10000 ||
            (total += info.isFile() ? info.size() : 0) > 512LL * 1024 * 1024) {
            *error = QT_TRANSLATE_NOOP("Status", "Unsafe or oversized plugin package");
            QDir(dest).removeRecursively();
            return false;
        }
        bool ok = info.isDir() ? QDir().mkpath(dest + "/" + rel)
                               : (QDir().mkpath(QFileInfo(dest + "/" + rel).path()) &&
                                  QFile::copy(from, dest + "/" + rel));
        if (!ok) {
            *error = QT_TRANSLATE_NOOP("Status", "Cannot copy plugin package");
            QDir(dest).removeRecursively();
            return false;
        }
    }
    if (!readManifest(dest, &manifest, error)) {
        QDir(dest).removeRecursively();
        return false;
    }
    *destination = dest;
    return true;
}
bool Runtime::validateGraph(const QJsonObject &desired, QString *error, const QStringList &roots) const {
    QSet<QString> complete;
    QStringList visiting;
    std::function<bool(const QString &)> visit = [&](const QString &id) {
        if (complete.contains(id))
            return true;
        if (visiting.contains(id)) {
            *error = "Dependency cycle: " + (visiting + QStringList{id}).join(" -> ");
            return false;
        }
        const auto state = desired.value(id).toObject();
        if (!state.value("enabled").toBool()) {
            *error = "Required plugin is missing or disabled: " + id;
            return false;
        }
        QJsonObject manifest;
        if (!readManifest(state.value("path").toString(), &manifest, error))
            return false;
        if (manifest.value("id").toString() != id) {
            *error = QT_TRANSLATE_NOOP("Status", "Plugin identity mismatch");
            return false;
        }
        visiting << id;
        for (auto dep : strings(manifest.value("requires").toArray()))
            if (!visit(dep))
                return false;
        visiting.removeLast();
        complete.insert(id);
        return true;
    };
    for (auto it = desired.begin(); it != desired.end(); ++it)
        if ((roots.isEmpty() || roots.contains(it.key())) &&
            it.value().toObject().value("enabled").toBool() && !visit(it.key()))
            return false;
    return true;
}
bool Runtime::initialize(bool safe) {
    QDir().mkpath(m_root);
    QString error;
    QLockFile lock(m_root + "/state.lock");
    if (!lock.tryLock(1000))
        return fail(QT_TRANSLATE_NOOP("Status", "Plugin configuration is busy"));
    m_initializing = true;
    struct InitializationGuard {
        bool &flag;
        ~InitializationGuard() { flag = false; }
    } guard{m_initializing};
    const bool existing = QFileInfo::exists(m_root + "/state.json");
    if (existing) {
        if (!readJson(m_root + "/state.json", &m_state, &error))
            return fail("Configuration unreadable; retained without overwrite: " + error);
        if (m_state.value("schema").toInt() != 1 || !m_state.value("plugins").isObject())
            return fail(QT_TRANSLATE_NOOP("Status", "Unsupported plugin state"));
        m_savedState = m_state;
    } else {
        m_state = {{"schema", 1}, {"plugins", QJsonObject{}}};
    }
    QStringList staged;
    if ((!existing || !safe) && !syncBundles(existing, &staged)) {
        if (!existing)
            return false;
        // Invalid updates leave the last committed profile usable.
        m_state = m_savedState;
    }
    const auto desired = m_state.value("plugins").toObject();
    for (auto it = desired.begin(); it != desired.end(); ++it) {
        auto e = std::make_unique<Entry>();
        auto v = it.value().toObject();
        e->path = v.value("path").toString();
        e->enabled = v.value("enabled").toBool();
        if (!readManifest(e->path, &e->manifest, &error))
            e->error = error;
        else if (e->manifest.value("id").toString() != it.key())
            e->error = QT_TRANSLATE_NOOP("Status", "State identity mismatch");
        m_entries.emplace(it.key(), std::move(e));
    }
    if (!safe)
        for (auto &[id, e] : m_entries) {
            QStringList stack;
            activate(id, stack);
        }
    // Commit only after enabled replacements start. Native modules already loaded
    // in this process stay mapped until exit, so recovery takes effect on restart.
    for (const auto &[id, entry] : m_entries) {
        if (existing && staged.contains(entry->path) && entry->enabled && !entry->active) {
            m_state = m_savedState;
            return fail("Plugin upgrade failed; previous configuration retained: " + id + ": " + entry->error);
        }
    }
    if (m_state != m_savedState && !saveState())
        return false;
    if (existing && !staged.isEmpty())
        QFile::remove(m_root + "/bundle-attempt.json");
    m_pending = false;
    emit panelsChanged();
    emit changed();
    return true;
}
bool Runtime::activate(const QString &id, QStringList &stack) {
    auto it = m_entries.find(id);
    if (it == m_entries.end())
        return false;
    auto &e = *it->second;
    if (e.active)
        return true;
    if (!e.enabled || !e.error.isEmpty())
        return false;
    if (stack.contains(id)) {
        e.error = "Dependency cycle: " + (stack + QStringList{id}).join(" -> ");
        return false;
    }
    stack << id;
    for (auto dep : strings(e.manifest.value("requires").toArray()))
        if (!activate(dep, stack)) {
            if (e.error.isEmpty())
                e.error = "Unavailable dependency: " + dep;
            stack.removeLast();
            return false;
        }
    stack.removeLast();
    e.loader = std::make_unique<QPluginLoader>(e.path + "/" + e.manifest.value("entry").toString());
    // QML may retain registered type callbacks until process exit. Keep native
    // libraries mapped; stop objects now, OS releases modules at exit.
    e.loader->setLoadHints(QLibrary::PreventUnloadHint);
    e.plugin = qobject_cast<sdk::Plugin *>(e.loader->instance());
    if (!e.plugin) {
        e.error = e.loader->errorString();
        return false;
    }
    e.context = std::make_unique<Context>(*this, id);
    try {
        e.active = e.plugin->start(*e.context, &e.error);
    } catch (const std::exception &ex) {
        e.error = QString::fromUtf8(ex.what());
    } catch (...) {
        e.error = QT_TRANSLATE_NOOP("Status", "Plugin threw during startup");
    }
    if (!e.active) {
        if (e.error.isEmpty())
            e.error = QT_TRANSLATE_NOOP("Status", "Plugin startup failed");
        try {
            e.plugin->stop();
        } catch (...) {
        }
        clearOwner(id);
        e.context.reset();
        return false;
    }
    m_order << id;
    return true;
}
void Runtime::clearOwner(const QString &id) {
    std::erase_if(m_commands, [&](auto &v) { return v.second.owner == id; });
    std::erase_if(m_services, [&](auto &v) { return v.second.owner == id; });
    std::erase_if(m_decoders, [&](auto &v) { return v.second.owner == id; });
    std::erase_if(m_sources, [&](auto &v) { return v.second.owner == id; });
    std::erase_if(m_raw, [&](auto &v) { return v.owner == id; });
    std::erase_if(m_frames, [&](auto &v) { return v.owner == id; });
    std::erase_if(m_events, [&](auto &v) { return v.owner == id; });
    std::erase_if(m_panels, [&](auto &v) { return v.owner == id; });
}
void Runtime::shutdown() {
    if (!m_streamOwner.isEmpty()) {
        auto i = m_entries.find(m_streamOwner);
        if (i != m_entries.end() && i->second->context)
            i->second->context->endStream();
    }
    for (auto it = m_order.crbegin(); it != m_order.crend(); ++it) {
        auto &e = *m_entries.at(*it);
        try {
            e.plugin->stop();
        } catch (...) {
        }
        clearOwner(*it);
        e.active = false;
        e.context.reset();
    }
    m_order.clear();
    emit panelsChanged();
}
bool Runtime::publish(const QJsonObject &f, QString *error) {
    if (!f.value("device_time_us").isDouble() || f.value("device_time_us").toDouble() < 0 ||
        !f.value("values").isObject()) {
        *error = "Invalid stream frame: expected device_time_us and values";
        return false;
    }
    const auto values = f.value("values").toObject();
    for (auto it = values.begin(); it != values.end(); ++it)
        if (it.key().isEmpty() || !it.value().isDouble() || !std::isfinite(it.value().toDouble())) {
            *error = "Invalid channel value";
            return false;
        }
    for (auto &s : m_frames)
        if (!s.value(f, error))
            return false;
    return true;
}
void Runtime::event(const QJsonObject &e) {
    for (auto &s : m_events)
        s.value(e);
}
QVariantList Runtime::plugins() const {
    QVariantList out;
    auto desired = m_state.value("plugins").toObject();
    QSet<QString> ids;
    for (auto i = desired.begin(); i != desired.end(); ++i)
        ids.insert(i.key());
    for (auto &[id, e] : m_entries)
        ids.insert(id);
    auto sorted = ids.values();
    sorted.sort();
    for (auto id : sorted) {
        auto i = m_entries.find(id);
        auto e = i == m_entries.end() ? nullptr : i->second.get();
        const auto saved = desired.value(id).toObject();
        const auto manifest = e ? e->manifest : QJsonObject{};
        out.append(QVariantMap{{"id", id},
                               {"version", manifest.value("version").toString()},
                               {"origin", saved.value("origin").toString("legacy")},
                               {"requires", manifest.value("requires").toArray().toVariantList()},
                               {"rollbackAvailable", saved.contains("previous")},
                               {"pending", !e || saved.value("path").toString() != e->path ||
                                           saved.value("enabled").toBool() != e->enabled},
                               {"name", e ? e->manifest.value("name").toString(id) : id},
                               {"active", e && e->active},
                               {"enabled", desired.value(id).toObject().value("enabled").toBool()},
                               {"installed", desired.contains(id)},
                               {"error", e ? e->error : QString()}});
    }
    return out;
}
QVariantList Runtime::panels() const {
    QVariantList out;
    for (auto &p : m_panels)
        out.append(p.value);
    std::sort(out.begin(), out.end(), [](const QVariant &a, const QVariant &b) {
        auto left = a.toMap(), right = b.toMap();
        if (left.value("order").toInt() != right.value("order").toInt())
            return left.value("order").toInt() < right.value("order").toInt();
        return left.value("key").toString() < right.value("key").toString();
    });
    return out;
}
QStringList Runtime::commands() const {
    QStringList out;
    for (auto &[n, v] : m_commands)
        out << n;
    return out;
}
QStringList Runtime::dependents(const QString &id) const {
    QStringList result, targets{id};
    auto desired = m_state.value("plugins").toObject();
    bool added;
    do {
        added = false;
        for (auto it = desired.begin(); it != desired.end(); ++it) {
            if (targets.contains(it.key()) || !it.value().toObject().value("enabled").toBool())
                continue;
            QJsonObject o;
            QString error;
            if (!readManifest(it.value().toObject().value("path").toString(), &o, &error))
                continue;
            for (auto d : strings(o.value("requires").toArray()))
                if (targets.contains(d)) {
                    targets << it.key();
                    result << it.key();
                    added = true;
                    break;
                }
        }
    } while (added);
    return result;
}
bool Runtime::install(const QString &directory) {
    QString path = directory.startsWith("file:") ? QUrl(directory).toLocalFile() : directory;
    QJsonObject o;
    QString error, destination;
    if (!readManifest(path, &o, &error))
        return fail(error);
    auto desired = m_state.value("plugins").toObject();
    const auto id = o.value("id").toString();
    if (desired.contains(id))
        return fail("Already installed: " + id +
                    ". Uninstall first; settings and data are retained.");
    desired.insert(id, QJsonObject{{"path", path}, {"enabled", true}});
    if (!validateGraph(desired, &error))
        return fail(error);
    if (!copyPackage(path, &destination, &error))
        return fail(error);
    desired.insert(id, QJsonObject{{"path", destination}, {"enabled", true}, {"origin", "manual"}});
    m_state.insert("plugins", desired);
    if (!saveState())
        return false;
    m_message = QT_TRANSLATE_NOOP("Status", "Installed; restart to apply");
    emit changed();
    return true;
}
bool Runtime::updatePlugin(const QString &id, const QString &directory) {
    const auto path = directory.startsWith("file:") ? QUrl(directory).toLocalFile() : directory;
    return replaceManual(id, path, false);
}
bool Runtime::rollbackPlugin(const QString &id) {
    const auto item = m_state.value("plugins").toObject().value(id).toObject();
    return replaceManual(id, item.value("previous").toString(), true);
}
bool Runtime::replaceManual(const QString &id, const QString &path, bool rollback) {
    auto desired = m_state.value("plugins").toObject();
    auto item = desired.value(id).toObject();
    if (item.value("origin") != "manual" || path.isEmpty())
        return fail("Expected a manually installed plugin and an available package");
    const auto previous = item.value("path").toString();
    QString error;
    QJsonObject manifest, old;
    if (!readManifest(path, &manifest, &error))
        return fail(error);
    if (manifest.value("id") != id)
        return fail(QT_TRANSLATE_NOOP("Status", "Plugin identity mismatch"));
    if (!rollback && readJson(previous + "/plugin.json", &old, &error) &&
        QVersionNumber::fromString(old.value("version").toString()) >
        QVersionNumber::fromString(manifest.value("version").toString()))
        return fail("Use rollback to restore the previous version");
    QString destination = path;
    if (!rollback && !copyPackage(path, &destination, &error))
        return fail(error);
    item.insert("path", destination);
    if (rollback)
        item.remove("previous");
    else
        item.insert("previous", previous);
    desired.insert(id, item);
    auto validation = desired;
    item.insert("enabled", true);
    validation.insert(id, item);
    if (validateGraph(validation, &error, {id})) {
        m_state.insert("plugins", desired);
        if (saveState()) {
            m_message = QT_TRANSLATE_NOOP("Status", "Restart to apply");
            emit changed();
            return true;
        }
        error = m_message;
    }
    if (!rollback)
        QDir(destination).removeRecursively();
    return fail(error);
}
bool Runtime::setEnabled(const QString &id, bool enabled, bool cascade) {
    auto desired = m_state.value("plugins").toObject();
    if (!desired.contains(id))
        return fail("Plugin not installed: " + id);
    auto affected = enabled ? QStringList{} : dependents(id);
    if (!affected.isEmpty() && !cascade)
        return fail("Also disable these dependents: " + affected.join(", "));
    affected << id;
    for (auto n : affected) {
        auto v = desired.value(n).toObject();
        v.insert("enabled", enabled);
        desired.insert(n, v);
    }
    QString error;
    if (enabled && !validateGraph(desired, &error))
        return fail(error);
    m_state.insert("plugins", desired);
    if (!saveState())
        return false;
    m_message = QT_TRANSLATE_NOOP("Status", "Restart to apply");
    emit changed();
    return true;
}
bool Runtime::uninstall(const QString &id, bool cascade) {
    auto desired = m_state.value("plugins").toObject();
    if (!desired.contains(id))
        return fail("Plugin not installed: " + id);
    const auto affected = dependents(id);
    if (!affected.isEmpty() && !cascade)
        return fail("Also disable these dependents: " + affected.join(", "));
    for (const auto &dependent : affected) {
        auto entry = desired.value(dependent).toObject();
        entry.insert("enabled", false);
        desired.insert(dependent, entry);
    }
    desired.remove(id);
    m_state.insert("plugins", desired);
    // Immutable package payloads remain on disk while an existing process could
    // still be using them. They are no longer discoverable after restart.
    if (!saveState())
        return false;
    m_message = QT_TRANSLATE_NOOP("Status", "Removed from next startup; data and settings retained");
    emit changed();
    return true;
}
bool Runtime::syncBundles(bool refresh, QStringList *staged) {
    auto desired = m_state.value("plugins").toObject();
    QString error;
    QJsonObject previousAttempt, replacements;
    const auto journal = m_root + "/bundle-attempt.json";
    if (refresh && QFileInfo::exists(journal) && !readJson(journal, &previousAttempt, &error))
        return fail(error);
    auto abort = [&](const QString &reason) {
        for (const auto &path : *staged)
            QDir(path).removeRecursively();
        staged->clear();
        return fail(reason);
    };
    const QDir bundles(m_defaults);
    for (const auto &id : bundles.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        auto item = desired.value(id).toObject();
        const auto origin = item.value("origin").toString();
        if (origin == "manual" || (refresh && !desired.contains(id)))
            continue;
        const auto source = bundles.filePath(id);
        QJsonObject manifest;
        if (!readManifest(source, &manifest, &error))
            return abort(error);
        if (manifest.value("id") != id)
            return abort("Bundle directory and plugin ID differ: " + id);
        const auto digest = packageDigest(source);
        if (digest.isEmpty())
            return abort("Cannot read bundled plugin: " + id);
        if (refresh) {
            const auto path = item.value("path").toString();
            QJsonObject old;
            readJson(path + "/plugin.json", &old, &error);
            if (origin != "bundled" && (!origin.isEmpty() || !legacyBundle(m_root, path, old, manifest)))
                continue;
            if (QVersionNumber::fromString(old.value("version").toString()) >
                QVersionNumber::fromString(manifest.value("version").toString()))
                continue;
            if (item.value("digest") == digest && QFileInfo::exists(path + "/plugin.json"))
                continue;
        }
        replacements.insert(id, digest);
    }
    if (replacements.isEmpty())
        return true;
    if (refresh && replacements == previousAttempt)
        return fail("Skipped a previously interrupted plugin upgrade");
    const auto changedIds = replacements.keys();
    for (const auto &id : changedIds) {
        auto item = desired.value(id).toObject();
        const auto digest = replacements.value(id).toString();
        QString path;
        if (!copyPackage(bundles.filePath(id), &path, &error))
            return abort(error);
        staged->append(path);
        if (packageDigest(path) != digest)
            return abort("Bundle changed during copy: " + id);
        item.insert("path", path);
        item.insert("origin", "bundled");
        item.insert("digest", digest);
        if (!refresh)
            item.insert("enabled", true);
        desired.insert(id, item);
    }
    if (!validateGraph(desired, &error, changedIds))
        return abort(error);
    // Write before loading native code. An interrupted process leaves the previous
    // profile intact and the next startup skips the same candidate payloads.
    if (refresh && !writeJson(journal, replacements, &error))
        return abort(error);
    m_state.insert("plugins", desired);
    return true;
}
bool Runtime::restoreDefaults() {
    QStringList staged;
    if (!syncBundles(false, &staged))
        return false;
    if (!saveState()) {
        for (const auto &path : staged)
            QDir(path).removeRecursively();
        return false;
    }
    QFile::remove(m_root + "/bundle-attempt.json");
    m_message = QT_TRANSLATE_NOOP("Status", "Default plugins restored; restart to apply");
    emit changed();
    return true;
}
int Runtime::manage(const QStringList &args, bool headless) {
    auto positional = args.mid(1);
    const bool json = positional.removeAll("--json") > 0;
    const bool cascade = positional.removeAll("--cascade") > 0;
    const auto action = positional.value(0, "list");
    const auto id = positional.value(1);
    const auto command = "plugins " + action;
    auto report = [&](int code, const QString &message) {
        if (json)
            return cliResult(command, code, QJsonObject{{"restartRequired", m_pending}}, message);
        QTextStream(code ? stderr : stdout) << message << Qt::endl;
        return code;
    };
    if (action == "list" && positional.size() <= 1) {
        const auto list = QJsonArray::fromVariantList(plugins());
        if (headless)
            return cliResult(command, 0, list);
        QTextStream(stdout) << QJsonDocument(list).toJson();
        return 0;
    }
    if (action == "info" && positional.size() == 2) {
        for (const auto &plugin : plugins()) {
            auto data = plugin.toMap();
            if (data.value("id") != id)
                continue;
            data.insert("dependents", dependents(id));
            return cliResult(command, 0, QJsonObject::fromVariantMap(data));
        }
        return report(2, "Plugin not installed: " + id);
    }
    bool ok;
    if (action == "install" && positional.size() == 2)
        ok = install(id);
    else if (action == "update" && positional.size() == 3)
        ok = updatePlugin(id, positional.at(2));
    else if (action == "rollback" && positional.size() == 2)
        ok = rollbackPlugin(id);
    else if (action == "uninstall" && positional.size() == 2)
        ok = uninstall(id, cascade);
    else if ((action == "enable" || action == "disable") && positional.size() == 2)
        ok = setEnabled(id, action == "enable", cascade);
    else if (action == "restore" && positional.size() == 1)
        ok = restoreDefaults();
    else
        return report(2, "Invalid plugin command or arguments");
    return report(ok ? 0 : 2, m_message);
}
int Runtime::execute(const QStringList &args, bool headless) {
    auto name = args.value(0);
    if (name == "plugins")
        return manage(args, headless);
    if (name == "commands") {
        QJsonArray available;
        for (const auto &[command, entry] : m_commands)
            available.append(QJsonObject{{"command", command}, {"plugin", entry.owner}});
        return cliResult(name, 0, QJsonObject{
            {"version", QCoreApplication::applicationVersion()},
            {"host", QJsonArray{"commands", "doctor", "version", "update check", "update download"}},
            {"plugins", QJsonArray{"list", "info", "install", "update", "rollback", "enable", "disable", "uninstall", "restore"}},
            {"extensions", available}});
    }
    if (name == "doctor") {
        bool healthy = true;
        for (const auto &[id, entry] : m_entries)
            if (entry->enabled && !entry->error.isEmpty())
                healthy = false;
        const QJsonObject data{{"ok", healthy}, {"version", QCoreApplication::applicationVersion()},
                               {"build", buildId()}, {"plugins", QJsonArray::fromVariantList(plugins())}};
        if (headless)
            return cliResult(name, healthy ? 0 : 3, data);
        QTextStream(stdout) << QJsonDocument(data).toJson();
        return healthy ? 0 : 3;
    }
    if (name.isEmpty() || name == "help" || name == "--help") {
        QTextStream(stdout) << "Akrion " << QCoreApplication::applicationVersion()
                            << "\nCommands: commands, version, doctor, update check/download, plugins "
                               "list/info/install/update/rollback/uninstall/enable/disable/restore, "
                            << commands().join(", ") << "\n--safe starts only the host\n--headless [--stdin] emits JSON lines\n";
        return 0;
    }
    auto i = m_commands.find(name);
    if (i == m_commands.end()) {
        if (args.contains("--json"))
            return cliResult(name, 2, {}, "Command unavailable: " + name);
        QTextStream(stderr) << "Command unavailable: " << name << Qt::endl;
        return 2;
    }
    if (headless) {
        const auto owner = i->second.owner;
        if (owner != "akrion.records" && owner != "akrion.algorithms" && owner != "akrion.serial")
            return cliResult(name, 2, {}, "No headless contract for plugin: " + owner);
        auto request = args;
        request.removeAll("--json");
        request.prepend("--json");
        request.prepend("--headless");
        return i->second.value(request);
    }
    return i->second.value(args);
}
} // namespace akrion::host
