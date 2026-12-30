#include "host/updates.h"
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QEventLoop>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QTimer>

using akrion::host::Updates;

class FixtureNetwork final : public QNetworkAccessManager {
  public:
    QString directory;
    QNetworkReply *createRequest(Operation op, const QNetworkRequest &request, QIODevice *body) override {
        auto path = request.url().host() == "api.github.com" ? "/releases" : "/package";
        return QNetworkAccessManager::createRequest(op, QNetworkRequest(QUrl::fromLocalFile(directory + path)), body);
    }
};

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    app.setApplicationVersion("0.3.0-rc.1");
    const QJsonArray releases{QJsonObject{{"tag_name", "v0.3.0-rc.10"}},
                              QJsonObject{{"tag_name", "v0.3.0-rc.2"}},
                              QJsonObject{{"tag_name", "v0.2.9"}},
                              QJsonObject{{"tag_name", "v1.0.0"}, {"draft", true}}};
    if (Updates::select(releases, app.applicationVersion(), "preview").value("latest") != "0.3.0-rc.10" ||
        Updates::select(releases, app.applicationVersion(), "stable").value("status") != "current" ||
        Updates::select({}, app.applicationVersion(), "stable").value("status") != "empty")
        return 1;
    QTemporaryDir temp;
    FixtureNetwork network;
    network.directory = temp.path();
    Updates updates(&network);
    QEventLoop loop;
    QObject::connect(&updates, &Updates::finished, &loop, &QEventLoop::quit);
    QTimer::singleShot(10000, &loop, &QEventLoop::quit);
#ifdef Q_OS_WIN
    const QString name = "Akrion-v0.3.0-windows-x64.zip", format = "zip";
#else
    const QString name = "Akrion-v0.3.0-linux-x64.deb", format = "deb";
#endif
    const QByteArray payload("test package");
    const auto digest = QCryptographicHash::hash(payload, QCryptographicHash::Sha256).toHex();
    const auto url = "https://github.com/Zw-awa/Akrion/releases/download/v0.3.0/" + name;
    QJsonObject asset{{"name", name}, {"browser_download_url", url}, {"state", "uploaded"},
                      {"digest", "sha256:" + QString::fromLatin1(digest)}};
    QJsonObject release{{"tag_name", "v0.3.0"}, {"assets", QJsonArray{asset}}};
    QFile feed(temp.filePath("releases"));
    if (!feed.open(QIODevice::WriteOnly) || feed.write(QJsonDocument(QJsonArray{release}).toJson()) < 0)
        return 2;
    feed.close();
    updates.check("stable");
    if (updates.busy())
        loop.exec();
    if (updates.result().value("status") != "available")
        return 3;
    QFile source(temp.filePath("package"));
    for (const auto &bytes : {QByteArray("broken"), payload}) {
        if (!source.open(QIODevice::WriteOnly) || source.write(bytes) != bytes.size())
            return 4;
        source.close();
        updates.download(format, temp.path());
        if (updates.busy())
            loop.exec();
        if (bytes != payload && (updates.result().value("error") != "SHA-256 mismatch" || QFile::exists(temp.filePath(name))))
            return 5;
    }
    QFile saved(temp.filePath(name));
    if (updates.result().value("status") != "downloaded" || !saved.open(QIODevice::ReadOnly) || saved.readAll() != payload)
        return 6;
    updates.download(format, temp.path());
    return updates.result().value("status") == "error" ? 0 : 7;
}
