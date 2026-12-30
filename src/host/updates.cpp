#include "updates.h"
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QTemporaryFile>
#include <QTimer>
#include <array>
#include <memory>

namespace akrion::host {
namespace {
using Version = std::array<int, 5>;
Version versionKey(const QString &text) {
    static const QRegularExpression pattern(
        R"(^(0|[1-9]\d{0,7})\.(0|[1-9]\d{0,7})\.(0|[1-9]\d{0,7})(?:-(alpha|beta|rc)\.([1-9]\d{0,7}))?$)");
    const auto match = pattern.match(text);
    if (!match.hasMatch())
        return {-1};
    const QStringList stages{"alpha", "beta", "rc", ""};
    return {match.captured(1).toInt(), match.captured(2).toInt(), match.captured(3).toInt(),
            int(stages.indexOf(match.captured(4))), match.captured(5).toInt()};
}
#ifdef Q_OS_WIN
const QString platform = "windows-x64";
const QMap<QString, QString> formats{{"exe", "-setup.exe"}, {"msi", ".msi"}, {"zip", ".zip"}};
#elif defined(Q_OS_LINUX)
const QString platform = "linux-x64";
const QMap<QString, QString> formats{{"AppImage", ".AppImage"}, {"deb", ".deb"}, {"rpm", ".rpm"}, {"tar.gz", ".tar.gz"}};
#else
const QString platform;
const QMap<QString, QString> formats;
#endif
} // namespace

QVariantMap Updates::select(const QJsonArray &releases, const QString &current, const QString &channel) {
    QVariantMap result{{"current", current}, {"channel", channel}, {"status", "empty"}};
    Version best = versionKey(current);
    for (const auto &item : releases) {
        const auto release = item.toObject();
        const QString tag = release.value("tag_name").toString();
        if (release.value("draft").toBool() || !tag.startsWith('v'))
            continue;
        const auto version = versionKey(tag.mid(1));
        if (version[0] < 0 || (channel == "stable" && (version[3] < 3 || release.value("prerelease").toBool())))
            continue;
        if (result.value("status") == "empty")
            result.insert("status", "current");
        if (version <= best)
            continue;
        best = version;
        const QString page = "https://github.com/Zw-awa/Akrion/releases/";
        result.insert("page", page + "tag/" + tag);
        result.insert("latest", tag.mid(1));
        result.insert("status", "available");
        QVariantMap assets;
        for (const auto &entry : release.value("assets").toArray()) {
            const auto asset = entry.toObject();
            const auto digest = asset.value("digest").toString();
            static const QRegularExpression sha("^sha256:[0-9a-f]{64}$");
            if (!sha.match(digest).hasMatch() || asset.value("state") != "uploaded")
                continue;
            for (auto it = formats.cbegin(); it != formats.cend(); ++it) {
                const auto name = "Akrion-" + tag + "-" + platform + it.value();
                const auto url = page + "download/" + tag + "/" + name;
                if (asset.value("name") == name && asset.value("browser_download_url") == url)
                    assets.insert(it.key(), QVariantMap{{"name", name}, {"url", url}, {"sha256", digest.mid(7)}});
            }
        }
        result.insert("assets", assets);
    }
    return result;
}

QNetworkReply *Updates::request(const QUrl &url, int timeout) {
    if (!m_network)
        m_network = new QNetworkAccessManager(this);
    QNetworkRequest request(url);
    request.setRawHeader("User-Agent", "Akrion/" + QCoreApplication::applicationVersion().toUtf8());
    request.setTransferTimeout(30000);
    auto reply = m_network->get(request);
    QTimer::singleShot(timeout, reply, &QNetworkReply::abort);
    connect(reply, &QNetworkReply::finished, reply, &QObject::deleteLater);
    m_busy = true;
    emit changed();
    return reply;
}
void Updates::finish(const QString &status, const QString &error) {
    m_busy = false;
    m_result.insert("status", status);
    m_result.insert("error", error);
    emit changed();
    emit finished();
}
void Updates::check(const QString &channel) {
    if (m_busy)
        return;
    m_result.clear();
    if (channel != "stable" && channel != "preview") {
        finish("error", "Expected stable or preview");
        return;
    }
    m_result.insert("status", "checking");
    auto reply = request(QUrl("https://api.github.com/repos/Zw-awa/Akrion/releases?per_page=100"), 30000);
    connect(reply, &QNetworkReply::finished, this, [this, reply, channel] {
        if (reply->error() != QNetworkReply::NoError)
            return finish("error", reply->errorString());
        const auto document = QJsonDocument::fromJson(reply->readAll());
        if (!document.isArray())
            return finish("error", "Invalid GitHub release response");
        m_result = select(document.array(), QCoreApplication::applicationVersion(), channel);
        finish(m_result.value("status").toString());
    });
}
void Updates::download(const QString &format, const QString &directory) {
    if (m_busy)
        return;
    const auto asset = m_result.value("assets").toMap().value(format).toMap();
    const QString root = directory.isEmpty() ? QStandardPaths::writableLocation(QStandardPaths::DownloadLocation) : directory;
    if (asset.isEmpty() || root.isEmpty() || !QDir().mkpath(root))
        return finish("error", "Missing verified asset or download directory");
    const auto path = QDir(root).absoluteFilePath(asset.value("name").toString());
    auto file = std::make_shared<QTemporaryFile>(path + ".XXXXXX");
    if (QFileInfo::exists(path))
        return finish("error", "File already exists: " + path);
    if (!file->open())
        return finish("error", file->errorString());
    m_result.insert("status", "downloading");
    auto reply = request(QUrl(asset.value("url").toString()), 600000);
    auto hash = std::make_shared<QCryptographicHash>(QCryptographicHash::Sha256);
    connect(reply, &QNetworkReply::readyRead, this, [reply, file, hash] {
        const auto bytes = reply->readAll();
        if (file->write(bytes) != bytes.size()) {
            reply->abort();
            return;
        }
        hash->addData(bytes);
    });
    connect(reply, &QNetworkReply::finished, this, [this, reply, file, hash, asset, path] {
        if (reply->error() != QNetworkReply::NoError)
            return finish("error", reply->errorString());
        if (hash->result().toHex() != asset.value("sha256").toByteArray())
            return finish("error", "SHA-256 mismatch");
        if (!file->flush() || !file->rename(path))
            return finish("error", file->errorString());
        file->setAutoRemove(false);
        m_result.insert("path", path);
        m_result.insert("folder", QUrl::fromLocalFile(QFileInfo(path).absolutePath()));
        finish("downloaded");
    });
}
} // namespace akrion::host
