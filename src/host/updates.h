#pragma once
#include <QJsonArray>
#include <QNetworkAccessManager>
#include <QVariantMap>

namespace akrion::host {
class Updates final : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantMap result READ result NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
  public:
    explicit Updates(QNetworkAccessManager *network = nullptr) : m_network(network) {}
    QVariantMap result() const { return m_result; }
    bool busy() const { return m_busy; }
    Q_INVOKABLE void check(const QString &channel);
    Q_INVOKABLE void download(const QString &format, const QString &directory);
    static QVariantMap select(const QJsonArray &releases, const QString &current, const QString &channel);
  signals:
    void changed();
    void finished();
  private:
    QNetworkReply *request(const QUrl &url, int timeout);
    void finish(const QString &status, const QString &error = {});
    QNetworkAccessManager *m_network = nullptr;
    QVariantMap m_result;
    bool m_busy = false;
};
} // namespace akrion::host
