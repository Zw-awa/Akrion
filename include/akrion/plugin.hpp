#pragma once

#include <QByteArray>
#include <QJsonObject>
#include <QObject>
#include <QStringList>
#include <QUrl>
#include <QVector>
#include <functional>
#include <memory>

// All calls are synchronous on the application's owning thread. Native plugins
// are trusted code. This interface is versioned, not a security boundary.
namespace akrion::sdk {
inline constexpr int apiVersion = 2;
struct DecodeResult {
    QVector<QJsonObject> frames;
    QVector<QJsonObject> events;
};
class Decoder {
  public:
    virtual ~Decoder() = default;
    virtual DecodeResult feed(const QByteArray &, quint64 hostTimeUs) = 0;
    virtual DecodeResult finish(quint64 hostTimeUs) = 0;
};
enum class ReadStatus { Data, Timeout, End, Error };
struct ReadResult {
    ReadStatus status = ReadStatus::Timeout;
    QByteArray bytes;
    QString error;
};
class Source {
  public:
    virtual ~Source() = default;
    virtual bool open(const QJsonObject &config, QString *error) = 0;
    virtual QJsonObject configuration() const { return {}; }
    virtual ReadResult read(int timeoutMs) = 0;
    virtual void close() = 0;
};
using Command = std::function<int(const QStringList &)>;
using FrameSink = std::function<bool(const QJsonObject &, QString *)>;
using RawSink = std::function<bool(const QByteArray &, quint64, QString *)>;
using EventSink = std::function<void(const QJsonObject &)>;
enum class PanelLocation { Tool, Main };
struct PanelDescriptor {
    QString id, title, icon;
    PanelLocation location = PanelLocation::Tool;
    int order = 100;
    QUrl url;
    QObject *controller = nullptr;
    QString activityProperty, activeLabel, idleLabel;
};
class Host {
  public:
    virtual ~Host() = default;
    virtual bool gui() const = 0;
    virtual QString packagePath() const = 0;
    virtual QJsonObject settings() const = 0;
    virtual bool saveSettings(const QJsonObject &, QString *) = 0;
    virtual bool addCommand(const QString &, Command) = 0;
    virtual bool addPanel(const PanelDescriptor &) = 0;
    virtual bool addService(const QString &, QObject *) = 0;
    virtual QObject *service(const QString &) const = 0;
    virtual bool addDecoder(const QString &, std::function<std::unique_ptr<Decoder>()>) = 0;
    virtual bool addSource(const QString &, std::function<std::unique_ptr<Source>()>) = 0;
    virtual QStringList sources() const = 0;
    virtual QStringList decoders() const = 0;
    virtual std::unique_ptr<Source> createSource(const QString &) = 0;
    virtual void onRaw(RawSink) = 0;
    virtual void onFrame(FrameSink) = 0;
    virtual void onEvent(EventSink) = 0;
    // One live stream at a time. Ownership prevents interleaved sources/replay.
    virtual bool beginStream(const QString &decoder, const QJsonObject &config, QString *) = 0;
    virtual bool ingest(const QByteArray &, quint64 hostTimeUs, QString *) = 0;
    virtual bool emitFrame(const QJsonObject &, QString *) = 0;
    virtual void emitEvent(const QJsonObject &) = 0;
    virtual void endStream() = 0;
    virtual void diagnostic(const QString &code, const QString &message) = 0;
};
class Plugin {
  public:
    virtual ~Plugin() = default;
    virtual bool start(Host &, QString *error) = 0;
    virtual void stop() = 0;
};
} // namespace akrion::sdk
#define AKRION_PLUGIN_IID "org.akrion.Plugin/2.0"
Q_DECLARE_INTERFACE(akrion::sdk::Plugin, AKRION_PLUGIN_IID)
