#pragma once
#include "core/frame_validator.h"
#include "core/run_storage.h"
#include "core/statistics.h"
#include <QDateTime>
#include <QVariantList>
#include <akrion/plugin.hpp>
class Recorder final : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool recording READ recording NOTIFY changed)
    Q_PROPERTY(QString messageArgument READ messageArgument NOTIFY changed)
    Q_PROPERTY(QString message READ message NOTIFY changed)
    Q_PROPERTY(QVariantList history READ history NOTIFY changed)
  public:
    explicit Recorder(akrion::sdk::Host &host);
    ~Recorder() override;
    bool recording() const { return writer && writer->isActive(); }
    QString message() const { return status; }
    QString messageArgument() const { return messageId; }
    QVariantList history() const;
    bool startCapture(const akrion::core::RunConfig &, const QString &root, const QString &source,
                      QString *error);
    bool finish(bool interrupted, QString *error);
    QString runId() const { return lastRunId; }
    QJsonObject summary() const { return lastSummary; }
    Q_INVOKABLE bool startRecording(const QString &name);
    Q_INVOKABLE bool stopRecording();
    Q_INVOKABLE bool replay(const QString &id);
    Q_INVOKABLE void refresh() { emit changed(); }
  signals:
    void changed();

  private:
    akrion::sdk::Host &host;
    akrion::core::RunConfig config;
    std::unique_ptr<akrion::core::RunWriter> writer;
    std::unique_ptr<akrion::core::RunStatistics> stats;
    std::unique_ptr<akrion::core::FrameValidator> validator;
    QString status, lastRunId, messageId;
    QJsonObject lastSummary;
    bool failed = false;
    bool streamActive = false;
    quint64 generatedSequence = 0;
};
int recordsCommand(akrion::sdk::Host &, Recorder &, const QStringList &);
