#pragma once
#include <QDateTime>
#include <QTimer>
#include <QElapsedTimer>
#include <QVariantMap>
#include <akrion/plugin.hpp>
class SourcePanel : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool running READ running NOTIFY changed)
    Q_PROPERTY(QString message READ message NOTIFY changed)
    Q_PROPERTY(QStringList decoders READ decoders CONSTANT)
  public:
    SourcePanel(akrion::sdk::Host &h, QString id) : host(h), sourceId(std::move(id)) {
        timer.setInterval(5);
        timer.setTimerType(Qt::PreciseTimer);
        connect(&timer, &QTimer::timeout, this, [this] { pump(); });
    }
    ~SourcePanel() override { stop(); }
    bool running() const { return bool(source); }
    QString message() const { return status; }
    QStringList decoders() const { return host.decoders(); }
    Q_INVOKABLE bool start(const QVariantMap &values, const QString &decoder) {
        stop();
        QString error;
        auto config = QJsonObject::fromVariantMap(values);
        source = host.createSource(sourceId);
        if (!source) {
            status = QT_TRANSLATE_NOOP("Status", "Source unavailable");
            emit changed();
            return false;
        }
        if (!source->open(config, &error)) {
            source.reset();
            status = error;
            emit changed();
            return false;
        }
        const auto effective = source->configuration();
        if (!host.beginStream(decoder, effective.isEmpty() ? config : effective, &error)) {
            source->close();
            source.reset();
            status = error;
            emit changed();
            return false;
        }
        timer.start();
        status = QT_TRANSLATE_NOOP("Status", "Running");
        emit changed();
        return true;
    }
    Q_INVOKABLE void stop() {
        timer.stop();
        if (source) {
            source->close();
            source.reset();
            host.endStream();
            status = QT_TRANSLATE_NOOP("Status", "Stopped");
            emit changed();
        }
    }
  signals:
    void changed();

  private:
    void pump() {
        // Drain bursts without monopolizing the GUI thread. Each read and all
        // plugin callbacks stay on the owning thread, preserving stream order.
        QElapsedTimer elapsed;
        elapsed.start();
        for (int batch = 0; source && batch < 16 && elapsed.nsecsElapsed() < 2000000; ++batch) {
            if (!pumpOne()) return;
        }
    }
    bool pumpOne() {
        auto result = source->read(0);
        if (result.status == akrion::sdk::ReadStatus::Timeout)
            return false;
        QString error = result.error;
        if (result.status == akrion::sdk::ReadStatus::Data &&
            host.ingest(result.bytes, quint64(QDateTime::currentMSecsSinceEpoch()) * 1000, &error))
            return true;
        const bool failed = result.status != akrion::sdk::ReadStatus::End;
        if (failed)
            host.diagnostic("source_error", error);
        stop();
        if (failed) {
            status = error;
            emit changed();
        }
        return false;
    }
    akrion::sdk::Host &host;
    QString sourceId, status;
    QTimer timer;
    std::unique_ptr<akrion::sdk::Source> source;
};
