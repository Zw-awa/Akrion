#include "core/frame_decoder.h"
#include "core/frame_validator.h"
#include "core/run_storage.h"
#include "core/statistics.h"
#include "core/types.h"
#include "package/runpackage.h"
#include "recorder.h"

#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRandomGenerator>
#include <QSaveFile>
#include <QSet>
#include <QStandardPaths>
#include <QTemporaryFile>
#include <QTextStream>
#include <QThread>

#include <atomic>
#include <cmath>
#include <cstdio>
#include <functional>
#include <numbers>
#include <optional>

#ifdef Q_OS_WIN
#include <windows.h>
#else
#include <csignal>
#endif

namespace {

using namespace akrion::core;

constexpr int kInternalError = 1;
constexpr int kCliError = 2;
constexpr int kIoError = 3;
constexpr int kValidationError = 4;
constexpr int kInterrupted = 130;

std::atomic_bool g_interrupted = false;

#ifdef Q_OS_WIN
BOOL WINAPI consoleHandler(DWORD type) {
    if (type == CTRL_C_EVENT || type == CTRL_BREAK_EVENT || type == CTRL_CLOSE_EVENT) {
        g_interrupted.store(true);
        return TRUE;
    }
    return FALSE;
}
#else
void signalHandler(int) {
    g_interrupted.store(true);
}
#endif

void installInterruptHandler() {
#ifdef Q_OS_WIN
    SetConsoleCtrlHandler(consoleHandler, TRUE);
#else
    std::signal(SIGINT, signalHandler);
    std::signal(SIGTERM, signalHandler);
#endif
}

struct CliContext {
    QTextStream out{stdout};
    QTextStream err{stderr};
    bool json = false;
    bool headless = false;
    bool verbose = false;
    QString command;
    RunStore store;
};

void writeJsonLine(QTextStream &stream, const QJsonObject &object) {
    stream << QJsonDocument(object).toJson(QJsonDocument::Compact) << Qt::endl;
}

QJsonObject resultEnvelope(const CliContext &context, bool ok, const QJsonValue &data,
                           const QString &message = {}) {
    QJsonObject object{{QStringLiteral("schema"), QStringLiteral("akrion.cli/1")},
                       {QStringLiteral("ok"), ok},
                       {QStringLiteral("command"), context.command}};
    if (!data.isUndefined())
        object.insert(QStringLiteral("data"), data);
    if (!message.isEmpty())
        object.insert(QStringLiteral("message"), message);
    return object;
}

int fail(CliContext &context, int exitCode, const QString &message,
         const QJsonObject &details = {}) {
    if (context.json) {
        auto object = resultEnvelope(context, false, details, message);
        object.insert(QStringLiteral("exit_code"), exitCode);
        writeJsonLine(context.out, object);
    } else {
        context.err << "error: " << message << Qt::endl;
    }
    return exitCode;
}

void succeed(CliContext &context, const QJsonValue &data, const QString &human = {});

void succeed(CliContext &context, const QJsonValue &data, const QString &human) {
    if (context.json)
        writeJsonLine(context.out, resultEnvelope(context, true, data));
    else if (!human.isEmpty())
        context.out << human << Qt::endl;
}

void streamEvent(CliContext &context, const QString &type, const QJsonObject &data) {
    if (context.json) {
        writeJsonLine(context.out,
                      {{QStringLiteral("schema"), QStringLiteral("akrion.cli.event/1")},
                       {QStringLiteral("command"), context.command},
                       {QStringLiteral("type"), type},
                       {QStringLiteral("data"), data}});
    } else if (type == QStringLiteral("progress")) {
        context.err << data.value(QStringLiteral("frames")).toInteger() << " frames\r";
        context.err.flush();
    } else if (type == QStringLiteral("duplicate")) {
        context.err << "matching experiment already exists: "
                    << data.value(QStringLiteral("path")).toString() << Qt::endl;
    }
}

RunConfig defaultConfig() {
    RunConfig config;
    config.name = QStringLiteral("demo-pid-step");
    config.deviceId = QStringLiteral("device-01");
    config.serial.portName = QStringLiteral("COM3");
    config.serial.baudRate = 115200;
    config.timing.algorithmPeriodUs = 1000;
    config.timing.emitPeriodUs = 10000;
    config.timing.maxDeviationUs = 1000;
    config.channels = {
        {QStringLiteral("target"),
         QStringLiteral("Target"),
         QString(),
         ChannelRole::Reference,
         QStringLiteral("Commanded value"),
         {}},
        {QStringLiteral("actual"),
         QStringLiteral("Actual"),
         QString(),
         ChannelRole::Measurement,
         QStringLiteral("Measured response"),
         {}},
        {QStringLiteral("control"),
         QStringLiteral("Control"),
         QString(),
         ChannelRole::Control,
         QStringLiteral("Algorithm output"),
         {}},
        {QStringLiteral("noise"),
         QStringLiteral("Noise"),
         QString(),
         ChannelRole::Disturbance,
         QStringLiteral("Injected demo disturbance"),
         {}},
        {QStringLiteral("error"),
         QStringLiteral("Error"),
         QString(),
         ChannelRole::Diagnostic,
         QStringLiteral("Reference minus measurement"),
         {}},
    };
    AlgorithmDefinition algorithm;
    algorithm.id = 1;
    algorithm.displayName = QStringLiteral("Demo PID");
    algorithm.implementationLanguage = ImplementationLanguage::Cpp;
    algorithm.sourceReference = QStringLiteral("builtin-demo");
    algorithm.revision = QStringLiteral("dev");
    algorithm.buildHash = QStringLiteral("local");
    algorithm.license = QStringLiteral("Apache-2.0");
    algorithm.parameters = {
        {QStringLiteral("kp"), 1.2}, {QStringLiteral("ki"), 0.08}, {QStringLiteral("kd"), 0.02}};
    config.algorithms = {algorithm};
    config.metrics = {
        {QStringLiteral("tracking_error"), QStringLiteral("target"), QStringLiteral("actual"), {}}};
    config.scenario = {
        {QStringLiteral("input"),
         QJsonObject{{QStringLiteral("component"), QStringLiteral("step")},
                     {QStringLiteral("version"), QStringLiteral("1.0.0")},
                     {QStringLiteral("parameters"),
                      QJsonObject{{QStringLiteral("profile"), QStringLiteral("step")},
                                  {QStringLiteral("offset"), 0.0},
                                  {QStringLiteral("amplitude"), 1.0},
                                  {QStringLiteral("step_at_s"), 2.0}}}}},
        {QStringLiteral("noise"),
         QJsonObject{{QStringLiteral("component"), QStringLiteral("gaussian")},
                     {QStringLiteral("version"), QStringLiteral("1.0.0")},
                     {QStringLiteral("parameters"),
                      QJsonObject{{QStringLiteral("profile"), QStringLiteral("gaussian")},
                                  {QStringLiteral("amplitude"), 0.02},
                                  {QStringLiteral("seed"), 1}}}}},
        {QStringLiteral("algorithm"),
         QJsonObject{{QStringLiteral("component"), QStringLiteral("p_control")},
                     {QStringLiteral("version"), QStringLiteral("1.0.0")},
                     {QStringLiteral("parameters"), algorithm.parameters}}},
        {QStringLiteral("seed"), 1},
    };
    return config;
}

bool readConfig(const QString &path, RunConfig *config, QString *error) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        if (error)
            *error = QStringLiteral("cannot open config %1: %2").arg(path, file.errorString());
        return false;
    }
    QJsonParseError parseError;
    const auto document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        if (error)
            *error = QStringLiteral("invalid config JSON: %1").arg(parseError.errorString());
        return false;
    }
    return runConfigFromJson(document.object(), config, error);
}

bool writeJsonFile(const QString &path, const QJsonObject &object, bool overwrite, QString *error) {
    if (!overwrite && QFileInfo::exists(path)) {
        if (error)
            *error = QStringLiteral("file already exists: %1").arg(path);
        return false;
    }
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        if (error)
            *error = QStringLiteral("cannot create %1: %2").arg(path, file.errorString());
        return false;
    }
    const auto bytes = QJsonDocument(object).toJson(QJsonDocument::Indented);
    if (file.write(bytes) != bytes.size() || !file.commit()) {
        if (error)
            *error = QStringLiteral("cannot write %1: %2").arg(path, file.errorString());
        return false;
    }
    return true;
}

QString csvCell(const QString &value) {
    if (!value.contains(QLatin1Char(',')) && !value.contains(QLatin1Char('"')) &&
        !value.contains(QLatin1Char('\n')) && !value.contains(QLatin1Char('\r')))
        return value;
    auto escaped = value;
    escaped.replace(QStringLiteral("\""), QStringLiteral("\"\""));
    return QLatin1Char('"') + escaped + QLatin1Char('"');
}

QString resolvedRunPath(const CliContext &context, const QString &idOrPath) {
    return context.store.resolve(idOrPath);
}

QJsonObject manifestResult(const RunInfo &info) {
    auto object = toJson(info.manifest);
    object.insert(QStringLiteral("path"), info.path);
    return object;
}

int commandInit(CliContext &context, const QCommandLineParser &parser,
                const QStringList &positional) {
    const auto path =
        positional.size() >= 2 ? positional.at(1) : QStringLiteral("akrion.config.json");
    QString error;
    if (!writeJsonFile(path, toJson(defaultConfig()), parser.isSet(QStringLiteral("force")),
                       &error))
        return fail(context, kIoError, error);
    succeed(context, QJsonObject{{QStringLiteral("path"), QFileInfo(path).absoluteFilePath()}},
            QStringLiteral("Created %1").arg(QFileInfo(path).absoluteFilePath()));
    return 0;
}

int commandRunsList(CliContext &context, const QCommandLineParser &parser) {
    const auto statusFilter = parser.value(QStringLiteral("status"));
    const auto signatureFilter = parser.value(QStringLiteral("signature"));
    QJsonArray result;
    for (const auto &info : context.store.list()) {
        if (!statusFilter.isEmpty() && runStatusName(info.manifest.status) != statusFilter)
            continue;
        if (!signatureFilter.isEmpty() && info.manifest.experimentSignature != signatureFilter)
            continue;
        result.append(manifestResult(info));
    }
    if (context.json)
        succeed(context, result);
    else if (result.isEmpty())
        context.out << "No runs found in " << context.store.root() << '\n';
    else
        for (const auto &value : result) {
            const auto run = value.toObject();
            context.out << run.value(QStringLiteral("run_id")).toString() << "  "
                        << run.value(QStringLiteral("status")).toString() << "  "
                        << run.value(QStringLiteral("frame_count")).toInteger() << " frames  "
                        << run.value(QStringLiteral("name")).toString() << '\n';
        }
    context.out.flush();
    return 0;
}

int commandRunsShow(CliContext &context, const QStringList &positional) {
    if (positional.size() < 3)
        return fail(context, kCliError, QStringLiteral("usage: akrion runs show <run-id>"));
    const auto path = resolvedRunPath(context, positional.at(2));
    if (path.isEmpty())
        return fail(context, kIoError, QStringLiteral("run not found"));
    RunReader reader;
    QString error;
    if (!reader.open(path, &error))
        return fail(context, kValidationError, error);
    QJsonObject data{{QStringLiteral("path"), path},
                     {QStringLiteral("manifest"), toJson(reader.manifest())},
                     {QStringLiteral("config"), toJson(reader.config())},
                     {QStringLiteral("summary"), reader.summary()}};
    if (context.json)
        succeed(context, data);
    else
        context.out << QJsonDocument(data).toJson(QJsonDocument::Indented);
    context.out.flush();
    return 0;
}

QJsonObject packageResultJson(const akrion::PackageResult &result) {
    QJsonArray files;
    for (const auto &file : result.files)
        files.append(file);
    return {{QStringLiteral("output_path"), result.outputPath},
            {QStringLiteral("files"), files},
            {QStringLiteral("total_bytes"), static_cast<qint64>(result.totalBytes)},
            {QStringLiteral("message"), result.message}};
}

int commandValidate(CliContext &context, const QCommandLineParser &parser,
                    const QStringList &positional) {
    if (positional.size() < 2)
        return fail(context, kCliError, QStringLiteral("usage: akrion validate <path-or-run-id>"));
    const auto requested = positional.at(1);
    if (requested.endsWith(QStringLiteral(".akrion"), Qt::CaseInsensitive)) {
        const auto result = akrion::RunPackage::validate(requested);
        if (!result)
            return fail(context, kValidationError, result.message, packageResultJson(result));
        succeed(context, packageResultJson(result), QStringLiteral("Package is valid."));
        return 0;
    }
    const QFileInfo info(requested);
    if (info.isFile()) {
        RunConfig config;
        QString error;
        if (!readConfig(info.absoluteFilePath(), &config, &error))
            return fail(context, kValidationError, error);
        succeed(context,
                QJsonObject{{QStringLiteral("path"), info.absoluteFilePath()},
                            {QStringLiteral("config_signature"), configSignature(config)},
                            {QStringLiteral("experiment_signature"), experimentSignature(config)}},
                QStringLiteral("Configuration is valid."));
        return 0;
    }
    const auto path = resolvedRunPath(context, requested);
    if (path.isEmpty())
        return fail(context, kIoError, QStringLiteral("run not found"));
    RunReader reader;
    QString error;
    if (!reader.open(path, &error))
        return fail(context, kValidationError, error);
    if (parser.isSet(QStringLiteral("repair")) &&
        reader.manifest().status == RunStatus::Recording) {
        if (!context.store.recover(path, &error))
            return fail(context, kValidationError, error);
        if (!reader.open(path, &error))
            return fail(context, kValidationError, error);
    }
    const auto report = reader.validate(parser.isSet(QStringLiteral("repair")));
    QJsonArray errors;
    QJsonArray warnings;
    for (const auto &item : report.errors)
        errors.append(item);
    for (const auto &item : report.warnings)
        warnings.append(item);
    QJsonObject data{{QStringLiteral("path"), path},
                     {QStringLiteral("valid"), report.valid},
                     {QStringLiteral("repaired"), report.repaired},
                     {QStringLiteral("frame_count"), static_cast<qint64>(report.frameCount)},
                     {QStringLiteral("event_count"), static_cast<qint64>(report.eventCount)},
                     {QStringLiteral("raw_byte_count"), static_cast<qint64>(report.rawByteCount)},
                     {QStringLiteral("errors"), errors},
                     {QStringLiteral("warnings"), warnings}};
    if (!report.valid)
        return fail(context, kValidationError, QStringLiteral("run is invalid"), data);
    succeed(context, data,
            warnings.isEmpty() ? QStringLiteral("Run is valid.")
                               : QStringLiteral("Run is valid with warnings."));
    return 0;
}

int commandPack(CliContext &context, const QCommandLineParser &parser,
                const QStringList &positional) {
    if (positional.size() < 2)
        return fail(context, kCliError, QStringLiteral("usage: akrion pack <run-id>"));
    const auto path = resolvedRunPath(context, positional.at(1));
    if (path.isEmpty())
        return fail(context, kIoError, QStringLiteral("run not found"));
    RunReader reader;
    QString error;
    if (!reader.open(path, &error))
        return fail(context, kValidationError, error);
    if (reader.manifest().status == RunStatus::Recording)
        return fail(context, kValidationError, QStringLiteral("cannot pack an active run"));
    auto output = parser.value(QStringLiteral("output"));
    if (output.isEmpty())
        output = QDir::current().filePath(reader.manifest().runId + QStringLiteral(".akrion"));
    if (QFileInfo::exists(output) && !parser.isSet(QStringLiteral("force")))
        return fail(context, kIoError, QStringLiteral("output already exists: %1").arg(output));
    if (QFileInfo::exists(output))
        QFile::remove(output);
    const auto result = akrion::RunPackage::pack(path, output);
    if (!result)
        return fail(context, kIoError, result.message, packageResultJson(result));
    succeed(context, packageResultJson(result), QStringLiteral("Packed %1").arg(result.outputPath));
    return 0;
}

int commandUnpack(CliContext &context, const QCommandLineParser &parser,
                  const QStringList &positional) {
    if (positional.size() < 2)
        return fail(context, kCliError, QStringLiteral("usage: akrion unpack <file.akrion>"));
    auto destination = parser.value(QStringLiteral("output"));
    if (destination.isEmpty()) {
        auto base = QFileInfo(positional.at(1)).completeBaseName();
        destination = QDir(context.store.root()).filePath(base);
    }
    if (QFileInfo::exists(destination))
        return fail(context, kIoError,
                    QStringLiteral("destination already exists: %1").arg(destination));
    const auto result = akrion::RunPackage::unpack(positional.at(1), destination);
    if (!result)
        return fail(context, kValidationError, result.message, packageResultJson(result));
    succeed(context, packageResultJson(result),
            QStringLiteral("Unpacked %1").arg(result.outputPath));
    return 0;
}

std::optional<quint64> secondsOptionUs(const QCommandLineParser &parser, const QString &name,
                                       QString *error) {
    if (!parser.isSet(name))
        return std::nullopt;
    bool ok = false;
    const auto seconds = parser.value(name).toDouble(&ok);
    if (!ok || seconds < 0.0 || !std::isfinite(seconds)) {
        if (error)
            *error = QStringLiteral("--%1 must be a non-negative number").arg(name);
        return std::nullopt;
    }
    return static_cast<quint64>(seconds * 1000000.0);
}

int commandExport(CliContext &context, const QCommandLineParser &parser,
                  const QStringList &positional) {
    if (positional.size() < 2)
        return fail(context, kCliError, QStringLiteral("usage: akrion export <run-id>"));
    const auto path = resolvedRunPath(context, positional.at(1));
    if (path.isEmpty())
        return fail(context, kIoError, QStringLiteral("run not found"));
    RunReader reader;
    QString error;
    if (!reader.open(path, &error))
        return fail(context, kValidationError, error);
    auto format = parser.value(QStringLiteral("format")).toLower();
    if (format.isEmpty())
        format = QStringLiteral("csv");
    if (format != QStringLiteral("csv") && format != QStringLiteral("ndjson") &&
        format != QStringLiteral("summary-json"))
        return fail(context, kCliError,
                    QStringLiteral("unsupported export format: %1").arg(format));
    auto output = parser.value(QStringLiteral("output"));
    if (output.isEmpty()) {
        const auto suffix = format == QStringLiteral("csv")      ? QStringLiteral(".csv")
                            : format == QStringLiteral("ndjson") ? QStringLiteral(".ndjson")
                                                                 : QStringLiteral(".summary.json");
        output = QDir::current().filePath(reader.manifest().runId + suffix);
    }
    if (QFileInfo::exists(output) && !parser.isSet(QStringLiteral("force")))
        return fail(context, kIoError, QStringLiteral("output already exists: %1").arg(output));
    if (format == QStringLiteral("summary-json")) {
        if (!writeJsonFile(output, reader.summary(), true, &error))
            return fail(context, kIoError, error);
        succeed(context,
                QJsonObject{{QStringLiteral("path"), QFileInfo(output).absoluteFilePath()},
                            {QStringLiteral("format"), format}},
                QStringLiteral("Exported %1").arg(QFileInfo(output).absoluteFilePath()));
        return 0;
    }

    const auto fromUs = secondsOptionUs(parser, QStringLiteral("from"), &error);
    if (parser.isSet(QStringLiteral("from")) && !fromUs)
        return fail(context, kCliError, error);
    const auto toUs = secondsOptionUs(parser, QStringLiteral("to"), &error);
    if (parser.isSet(QStringLiteral("to")) && !toUs)
        return fail(context, kCliError, error);
    QStringList channels;
    if (parser.isSet(QStringLiteral("channels"))) {
        for (auto key :
             parser.value(QStringLiteral("channels")).split(QLatin1Char(','), Qt::SkipEmptyParts)) {
            key = key.trimmed();
            if (!key.isEmpty() && !channels.contains(key))
                channels.append(key);
        }
    } else {
        for (const auto &channel : reader.config().channels)
            channels.append(channel.key);
    }
    QSaveFile file(output);
    if (!file.open(QIODevice::WriteOnly))
        return fail(context, kIoError,
                    QStringLiteral("cannot create %1: %2").arg(output, file.errorString()));
    bool writeOk = true;
    quint64 exported = 0;
    if (format == QStringLiteral("csv")) {
        QStringList header{QStringLiteral("device_time_us"),
                           QStringLiteral("host_receive_time_us"),
                           QStringLiteral("algo_tick"),
                           QStringLiteral("emit_tick"),
                           QStringLiteral("seq"),
                           QStringLiteral("algo_id"),
                           QStringLiteral("algo_enabled")};
        for (const auto &channel : channels)
            header.append(channel);
        const auto bytes = header.join(QLatin1Char(',')).toUtf8() + '\n';
        writeOk = file.write(bytes) == bytes.size();
    }
    if (writeOk &&
        !reader.forEachFrame(
            [&](const Frame &frame) {
                if (fromUs && frame.deviceTimeUs < *fromUs)
                    return true;
                if (toUs && frame.deviceTimeUs > *toUs)
                    return false;
                QByteArray bytes;
                if (format == QStringLiteral("ndjson")) {
                    bytes = QJsonDocument(toJson(frame)).toJson(QJsonDocument::Compact) + '\n';
                } else {
                    QStringList row{
                        QString::number(frame.deviceTimeUs),
                        frame.hostReceiveTimeUs ? QString::number(*frame.hostReceiveTimeUs)
                                                : QString(),
                        QString::number(frame.algoTick),
                        QString::number(frame.emitTick),
                        QString::number(frame.seq),
                        QString::number(frame.algoId),
                        frame.algoEnabled ? QStringLiteral("true") : QStringLiteral("false")};
                    for (const auto &channel : channels) {
                        const auto it = frame.values.constFind(channel);
                        row.append(it == frame.values.cend()
                                       ? QString()
                                       : QString::number(it.value(), 'g', 17));
                    }
                    for (auto &cell : row)
                        cell = csvCell(cell);
                    bytes = row.join(QLatin1Char(',')).toUtf8() + '\n';
                }
                if (file.write(bytes) != bytes.size()) {
                    writeOk = false;
                    return false;
                }
                ++exported;
                return true;
            },
            &error)) {
        file.cancelWriting();
        return fail(context, kIoError, error);
    }
    if (!writeOk || !file.commit()) {
        file.cancelWriting();
        return fail(context, kIoError, QStringLiteral("cannot write export %1").arg(output));
    }
    succeed(context,
            QJsonObject{{QStringLiteral("path"), QFileInfo(output).absoluteFilePath()},
                        {QStringLiteral("format"), format},
                        {QStringLiteral("frames"), static_cast<qint64>(exported)}},
            QStringLiteral("Exported %1 frame(s) to %2")
                .arg(exported)
                .arg(QFileInfo(output).absoluteFilePath()));
    return 0;
}

bool interruptibleSleep(quint64 microseconds) {
    while (microseconds > 0 && !g_interrupted.load()) {
        const auto slice = qMin<quint64>(microseconds, 50000);
        QThread::usleep(static_cast<unsigned long>(slice));
        microseconds -= slice;
    }
    return !g_interrupted.load();
}

int commandReplay(akrion::sdk::Host &host, CliContext &context, const QCommandLineParser &parser,
                  const QStringList &positional) {
    if (positional.size() < 2)
        return fail(context, kCliError, QStringLiteral("usage: akrion replay <run-id>"));
    const auto path = resolvedRunPath(context, positional.at(1));
    if (path.isEmpty())
        return fail(context, kIoError, QStringLiteral("run not found"));
    RunReader reader;
    QString error;
    if (!reader.open(path, &error))
        return fail(context, kValidationError, error);
    bool speedOk = false;
    const auto speed = parser.value(QStringLiteral("speed")).toDouble(&speedOk);
    if (!speedOk || speed <= 0.0 || !std::isfinite(speed))
        return fail(context, kCliError, QStringLiteral("--speed must be greater than zero"));
    const auto fromUs = secondsOptionUs(parser, QStringLiteral("from"), &error);
    if (parser.isSet(QStringLiteral("from")) && !fromUs)
        return fail(context, kCliError, error);
    const auto toUs = secondsOptionUs(parser, QStringLiteral("to"), &error);
    if (parser.isSet(QStringLiteral("to")) && !toUs)
        return fail(context, kCliError, error);
    const bool emitFrames = parser.isSet(QStringLiteral("frames"));
    if (!host.beginStream({}, toJson(reader.config()), &error))
        return fail(context, 2, error);
    struct EndReplay {
        akrion::sdk::Host &host;
        ~EndReplay() { host.endStream(); }
    } endReplay{host};
    bool delivered = true;
    QVector<DecodeError> decodeErrors;
    std::optional<quint64> previousTime;
    quint64 replayed = 0;
    streamEvent(
        context, QStringLiteral("started"),
        {{QStringLiteral("run_id"), reader.manifest().runId}, {QStringLiteral("speed"), speed}});
    if (!reader.forEachFrame(
            [&](const Frame &frame) {
                if (g_interrupted.load())
                    return false;
                if (fromUs && frame.deviceTimeUs < *fromUs)
                    return true;
                if (toUs && frame.deviceTimeUs > *toUs)
                    return false;
                if (previousTime && frame.deviceTimeUs > *previousTime) {
                    const auto delay =
                        static_cast<quint64>((frame.deviceTimeUs - *previousTime) / speed);
                    if (!interruptibleSleep(delay))
                        return false;
                }
                previousTime = frame.deviceTimeUs;
                if (!(delivered = host.emitFrame(toJson(frame), &error)))
                    return false;
                ++replayed;
                if (emitFrames && context.headless)
                    streamEvent(context, "frame", toJson(frame));
                else if (emitFrames)
                    writeJsonLine(context.out, toJson(frame));
                return true;
            },
            &error, &decodeErrors))
        return fail(context, kIoError, error);
    if (!delivered || !decodeErrors.isEmpty())
        return fail(context, kIoError,
                    error.isEmpty() ? QStringLiteral("Invalid replay records") : error);
    const QJsonObject data{{QStringLiteral("run_id"), reader.manifest().runId},
                           {QStringLiteral("frames"), static_cast<qint64>(replayed)},
                           {QStringLiteral("interrupted"), g_interrupted.load()}};
    if (g_interrupted.load()) {
        if (context.headless)
            return fail(context, kInterrupted, "Replay interrupted", data);
        streamEvent(context, QStringLiteral("interrupted"), data);
        return kInterrupted;
    }
    if (context.headless)
        succeed(context, data);
    else if (context.json)
        streamEvent(context, QStringLiteral("completed"), data);
    else
        context.out << "Replayed " << replayed << " frame(s).\n";
    context.out.flush();
    return 0;
}

} // namespace

int recordsCommand(akrion::sdk::Host &host, Recorder &recorder, const QStringList &args) {
    QCoreApplication::setApplicationName(QStringLiteral("akrion"));
    QCoreApplication::setApplicationVersion(QStringLiteral(AKRION_VERSION));
    QCoreApplication::setOrganizationName(QStringLiteral("Akrion"));
    installInterruptHandler();

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral(
        "Real-device experiment recorder and replay tool\n\n"
        "Commands: doctor, ports, components, init, record, demo, validate, runs list, "
        "runs show, replay, export, pack, unpack"));
    parser.addHelpOption();
    parser.addOption({"headless", "Require bounded capture in automation"});
    parser.addVersionOption();
    parser.addPositionalArgument(QStringLiteral("command"), QStringLiteral("Command to execute"));
    parser.addPositionalArgument(QStringLiteral("arguments"), QStringLiteral("Command arguments"),
                                 QStringLiteral("[arguments...]"));
    parser.addOption({"decoder", "Decoder service id", "id", "akrion.ndjson"});
    parser.addOptions({
        {{QStringLiteral("s"), QStringLiteral("store")},
         QStringLiteral("Run store root"),
         QStringLiteral("path")},
        {QStringLiteral("json"), QStringLiteral("Emit machine-readable JSON or NDJSON")},
        {QStringLiteral("verbose"), QStringLiteral("Print diagnostic details")},
        {{QStringLiteral("c"), QStringLiteral("config")},
         QStringLiteral("Configuration JSON"),
         QStringLiteral("file")},
        {QStringLiteral("force"), QStringLiteral("Overwrite an existing output")},
        {QStringLiteral("repair"), QStringLiteral("Repair trailing partial run records")},
        {QStringLiteral("port"), QStringLiteral("Override serial port"), QStringLiteral("name")},
        {QStringLiteral("baud"), QStringLiteral("Override baud rate"), QStringLiteral("rate")},
        {QStringLiteral("duration"), QStringLiteral("Capture duration in seconds"),
         QStringLiteral("seconds")},
        {QStringLiteral("name"), QStringLiteral("Override run name"), QStringLiteral("name")},
        {QStringLiteral("seed"), QStringLiteral("Override demo random seed"),
         QStringLiteral("number")},
        {QStringLiteral("speed"), QStringLiteral("Replay speed multiplier"),
         QStringLiteral("factor"), QStringLiteral("1")},
        {QStringLiteral("from"), QStringLiteral("Start time in seconds"),
         QStringLiteral("seconds")},
        {QStringLiteral("to"), QStringLiteral("End time in seconds"), QStringLiteral("seconds")},
        {QStringLiteral("frames"), QStringLiteral("Emit replayed frames")},
        {QStringLiteral("format"), QStringLiteral("Export format: csv, ndjson, summary-json"),
         QStringLiteral("format")},
        {{QStringLiteral("o"), QStringLiteral("output")},
         QStringLiteral("Output path"),
         QStringLiteral("path")},
        {QStringLiteral("channels"), QStringLiteral("Comma-separated exported channels"),
         QStringLiteral("keys")},
        {QStringLiteral("status"), QStringLiteral("Filter runs by status"),
         QStringLiteral("status")},
        {QStringLiteral("signature"), QStringLiteral("Filter runs by experiment signature"),
         QStringLiteral("sha256")},
    });
    if (!parser.parse(QStringList{"akrion"} + args)) {
        if (args.contains("--json")) {
            CliContext context;
            context.json = true;
            context.command = args.value(args.value(0) == "--headless" ? 2 : 0);
            return fail(context, 2, parser.errorText());
        }
        QTextStream(stderr) << parser.errorText() << Qt::endl;
        return 2;
    }
    if (parser.isSet("help")) {
        QTextStream(stdout) << parser.helpText();
        return 0;
    }

    const auto positional = parser.positionalArguments();
    if (positional.isEmpty())
        parser.showHelp(kCliError);
    QString command = positional.first().toLower();
    if (command == QStringLiteral("runs") && positional.size() >= 2)
        command += QLatin1Char(' ') + positional.at(1).toLower();
    const auto storeRoot = parser.value(QStringLiteral("store"));
    CliContext context;
    context.json = parser.isSet(QStringLiteral("json"));
    context.headless = parser.isSet("headless");
    context.verbose = parser.isSet(QStringLiteral("verbose"));
    context.command = command;
    context.store = RunStore(storeRoot);

    if (command == QStringLiteral("init"))
        return commandInit(context, parser, positional);
    if (command == "record" || command == "demo") {
        if (command == "record" && parser.isSet("headless") && !parser.isSet("duration"))
            return fail(context, 2, "Headless recording requires --duration");
        RunConfig config = defaultConfig();
        QString error;
        if (parser.isSet("config") && !readConfig(parser.value("config"), &config, &error))
            return fail(context, 2, error);
        if (parser.isSet("port"))
            config.serial.portName = parser.value("port");
        if (parser.isSet("baud")) {
            bool ok = false;
            int baud = parser.value("baud").toInt(&ok);
            if (!ok || baud <= 0)
                return fail(context, 2, "Invalid baud rate");
            config.serial.baudRate = baud;
        }
        if (parser.isSet("name"))
            config.name = parser.value("name");
        if (parser.isSet("seed")) {
            bool ok = false;
            auto seed = parser.value("seed").toUInt(&ok);
            if (!ok)
                return fail(context, 2, "Invalid seed");
            config.scenario.insert("seed", qint64(seed));
            auto noise = config.scenario.value("noise").toObject();
            auto parameters = noise.value("parameters").toObject();
            parameters.insert("seed", qint64(seed));
            noise.insert("parameters", parameters);
            config.scenario.insert("noise", noise);
        }
        const QString sourceId = command == "demo" ? "akrion.demo" : "akrion.serial";
        const QString decoderId = parser.value("decoder");
        auto source = host.createSource(sourceId);
        if (!source)
            return fail(context, 2, "Source plugin unavailable: " + sourceId);
        bool durationOk = true;
        double seconds = parser.isSet("duration") ? parser.value("duration").toDouble(&durationOk)
                                                  : (command == "demo" ? 10.0 : 0.0);
        if (!durationOk || !std::isfinite(seconds) || (parser.isSet("duration") && seconds <= 0) ||
            seconds > 86400)
            return fail(context, 2, "Duration must be >0 and <=86400 seconds");
        if (!source->open(toJson(config), &error))
            return fail(context, 3, error);
        if (!host.beginStream(decoderId, toJson(config), &error)) {
            source->close();
            return fail(context, 2, error);
        }
        if (!recorder.startCapture(config, context.store.root(), sourceId, &error)) {
            source->close();
            host.endStream();
            return fail(context, 3, error);
        }
        g_interrupted = false;
        QElapsedTimer clock;
        clock.start();
        bool ok = true;
        quint64 chunks = 0;
        const quint64 demoFrames = quint64(seconds * 1000000.0 / config.timing.emitPeriodUs);
        while ((command == "demo" ? chunks < demoFrames
                                  : seconds == 0 || clock.elapsed() < seconds * 1000) &&
               !g_interrupted.load()) {
            auto read = source->read(10);
            if (read.status == akrion::sdk::ReadStatus::End)
                break;
            if (read.status == akrion::sdk::ReadStatus::Error) {
                ok = false;
                error = read.error;
                break;
            }
            if (read.status == akrion::sdk::ReadStatus::Data) {
                if (!host.ingest(read.bytes, quint64(QDateTime::currentMSecsSinceEpoch()) * 1000,
                                 &error)) {
                    ok = false;
                    break;
                }
                ++chunks;
            }
        }
        source->close();
        if (!ok || g_interrupted.load())
            host.diagnostic("source_error", error.isEmpty() ? "Interrupted" : error);
        host.endStream();
        QString finishError;
        ok = recorder.finish(!ok || g_interrupted.load(), &finishError) && ok;
        if (g_interrupted.load())
            return fail(context, 130, "Capture interrupted; partial recording retained");
        if (!ok)
            return fail(context, 3, error.isEmpty() ? finishError : error);
        succeed(context, QJsonObject{{"run_id", recorder.runId()}, {"summary", recorder.summary()}},
                "Saved " + recorder.runId());
        return g_interrupted.load() ? 130 : 0;
    }
    if (command == QStringLiteral("validate"))
        return commandValidate(context, parser, positional);
    if (command == QStringLiteral("runs list"))
        return commandRunsList(context, parser);
    if (command == QStringLiteral("runs show"))
        return commandRunsShow(context, positional);
    if (command == QStringLiteral("replay"))
        return commandReplay(host, context, parser, positional);
    if (command == QStringLiteral("export"))
        return commandExport(context, parser, positional);
    if (command == QStringLiteral("pack"))
        return commandPack(context, parser, positional);
    if (command == QStringLiteral("unpack"))
        return commandUnpack(context, parser, positional);
    return fail(context, kCliError, QStringLiteral("unknown command: %1").arg(command));
}
