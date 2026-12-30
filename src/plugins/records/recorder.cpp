#include "recorder.h"
#include <QCoreApplication>
#include <QEventLoop>
using namespace akrion;
Recorder::Recorder(sdk::Host &h) : host(h) {
    config.name = "capture";
    config.deviceId = "device";
    host.onRaw([this](const QByteArray &b, quint64, QString *e) {
        if (!recording())
            return true;
        bool ok = writer->appendRaw(b, e);
        if (!ok) {
            failed = true;
            status = *e;
            emit changed();
        }
        return ok;
    });
    host.onFrame([this](const QJsonObject &object, QString *e) {
        if (!recording())
            return true;
        // The storage format remains akrion.frame/1. Algorithm fields are optional
        // in the SDK and supplied here when recording a generic third-party frame.
        auto o = object;
        if (!o.contains("schema"))
            o.insert("schema", "akrion.frame/1");
        if (!o.contains("seq"))
            o.insert("seq", qint64(generatedSequence));
        ++generatedSequence;
        for (auto key : {"algo_tick", "emit_tick", "algo_id"})
            if (!o.contains(key))
                o.insert(key, 0);
        if (!o.contains("algo_enabled"))
            o.insert("algo_enabled", true);
        core::Frame frame;
        if (!core::frameFromJson(o, &frame, e)) {
            failed = true;
            return false;
        }
        auto issues = validator->inspect(frame);
        // Optional algorithm metadata must not manufacture validation failures
        // for a generic SDK stream that only provides timestamps and values.
        issues.removeIf([&](const core::ValidationIssue &issue) {
            return (config.algorithms.isEmpty() && issue.code == "unknown_algorithm") ||
                   (config.channels.isEmpty() && issue.code == "unknown_channel") ||
                   (!object.contains("algo_tick") && issue.code == "algorithm_timing_violation") ||
                   (!object.contains("emit_tick") && issue.code == "emit_timing_violation");
        });
        stats->observeFrame(frame, issues);
        if (!writer->appendFrame(frame, e)) {
            failed = true;
            status = *e;
            emit changed();
            return false;
        }
        for (auto &issue : issues)
            if (!writer->appendEvent(core::validationIssueEvent(issue, frame), e)) {
                failed = true;
                return false;
            }
        return true;
    });
    host.onEvent([this](const QJsonObject &e) {
        auto type = e.value("type").toString();
        if (type == "stream_started") {
            streamActive = true;
            const auto c = e.value("config").toObject();
            QString error;
            if (c.contains("schema")) {
                core::RunConfig next;
                if (core::runConfigFromJson(c, &next, &error))
                    config = next;
            } else {
                config = {};
                config.name = "capture";
                config.deviceId = "device";
                config.scenario = c;
            }
            return;
        }
        if (type == "source_error" || type == "overload" || type == "sink_error")
            failed = true;
        if (type == "stream_ended") {
            streamActive = false;
            QString error;
            if (recording() && !finish(failed, &error)) {
                status = error;
                emit changed();
            }
            return;
        }
        if (recording()) {
            core::RunEvent event;
            event.type = type;
            event.message = e.value("message").toString();
            event.details = e;
            event.hostTimeUs = quint64(QDateTime::currentMSecsSinceEpoch()) * 1000;
            if (type == "parse_error") {
                core::DecodeError de;
                de.code = e.value("code").toString();
                de.message = event.message;
                stats->observeDecodeError(de);
                event.severity = core::EventSeverity::Error;
            }
            QString error;
            if (!writer->appendEvent(event, &error)) {
                failed = true;
                status = error;
                emit changed();
            }
        }
    });
}
Recorder::~Recorder() {
    QString error;
    if (recording())
        finish(true, &error);
}
bool Recorder::startCapture(const core::RunConfig &c, const QString &root, const QString &source,
                            QString *error) {
    if (recording()) {
        *error = QT_TRANSLATE_NOOP("Status", "Recording already active");
        return false;
    }
    config = c;
    writer = std::make_unique<core::RunWriter>();
    core::RunWriterOptions options;
    options.storeRoot = root;
    options.source = source;
    if (!writer->start(config, options, error)) {
        writer.reset();
        return false;
    }
    stats = std::make_unique<core::RunStatistics>(config);
    validator = std::make_unique<core::FrameValidator>(config);
    failed = false;
    generatedSequence = 0;
    lastRunId = writer->runId();
    messageId = lastRunId;
    status = QT_TRANSLATE_NOOP("Status", "Recording %1");
    emit changed();
    return true;
}
bool Recorder::finish(bool interrupted, QString *error) {
    if (!recording())
        return !failed;
    auto state =
        (interrupted || failed) ? core::RunStatus::Interrupted : core::RunStatus::Completed;
    lastSummary = stats->summary(state);
    bool ok = writer->finish(state, lastSummary, error);
    writer.reset();
    stats.reset();
    validator.reset();
    if (!ok)
        failed = true;
    messageId = lastRunId;
    status = ok ? QT_TRANSLATE_NOOP("Status", "Saved %1") : *error;
    emit changed();
    return ok && !failed;
}
bool Recorder::startRecording(const QString &name) {
    if (!streamActive) {
        status = QT_TRANSLATE_NOOP("Status", "Start a source before recording");
        emit changed();
        return false;
    }
    auto c = config;
    c.name = name.trimmed().isEmpty() ? "capture" : name;
    QString error;
    auto ok = startCapture(c, core::RunStore::defaultRoot(), "gui", &error);
    if (!ok) {
        status = error;
        emit changed();
    }
    return ok;
}
bool Recorder::stopRecording() {
    QString error;
    bool ok = finish(false, &error);
    if (!ok && !error.isEmpty()) {
        status = error;
        emit changed();
    }
    return ok;
}
QVariantList Recorder::history() const {
    QVariantList out;
    for (auto &info : core::RunStore().list())
        out.append(QVariantMap{{"id", info.manifest.runId},
                               {"name", info.manifest.name},
                               {"frames", qulonglong(info.manifest.frameCount)}});
    return out;
}
bool Recorder::replay(const QString &id) {
    if (recording()) {
        status = QT_TRANSLATE_NOOP("Status", "Stop recording before replay");
        emit changed();
        return false;
    }
    core::RunReader reader;
    QString error;
    auto path = core::RunStore().resolve(id);
    if (!reader.open(path, &error) ||
        !host.beginStream({}, core::toJson(reader.config()), &error)) {
        status = error;
        emit changed();
        return false;
    }
    bool delivered = true;
    quint64 count = 0;
    QVector<core::DecodeError> errors;
    bool ok = reader.forEachFrame(
        [&](const core::Frame &f) {
            delivered = host.emitFrame(core::toJson(f), &error);
            if (++count % 2000 == 0)
                QCoreApplication::processEvents(QEventLoop::ExcludeUserInputEvents);
            return delivered;
        },
        &error, &errors);
    bool eventsOk = reader.forEachEvent(
        [&](const core::RunEvent &e) {
            host.emitEvent(core::toJson(e));
            return true;
        },
        &error);
    host.endStream();
    ok = ok && eventsOk && delivered && errors.isEmpty();
    messageId = id;
    status = ok ? QT_TRANSLATE_NOOP("Status", "Replayed %1") : (error.isEmpty() ? QT_TRANSLATE_NOOP("Status", "Corrupt replay records") : error);
    emit changed();
    return ok;
}
