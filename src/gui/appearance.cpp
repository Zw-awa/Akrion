#include "appearance.h"
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QLockFile>
#include <QEvent>
#include <QLocale>
#include <QFile>
#include <QGuiApplication>
#include <QJsonDocument>
#include <QSaveFile>
#include <QStyleHints>
namespace akrion::gui {
Appearance::Appearance(QString root, QObject *parent)
    : QObject(parent), m_backupPath(root + "/appearance.backup.json"), m_path(root + "/appearance.json") {
    QDir().mkpath(root);
    QFile file(m_path);
    if (file.exists()) {
        QJsonParseError parse;
        if (file.open(QIODevice::ReadOnly)) {
            m_original = file.readAll();
            auto doc = QJsonDocument::fromJson(m_original, &parse);
            if (file.error() == QFile::NoError && parse.error == QJsonParseError::NoError && doc.isObject()) {
                auto object = doc.object();
                auto mode = object.value("theme").toString("light");
                if (QStringList{"light", "dark", "system"}.contains(mode))
                    m_mode = mode;
                const auto language = object.value("language").toString();
                if (language == "en" || language == "zh-CN")
                    m_language = language;
                if (object.value("updateChannel") == "preview")
                    m_updateChannel = "preview";
                m_layout = object.value("layout").toObject();
            } else {
                m_readable = false;
                m_error = QT_TRANSLATE_NOOP("Status", "Could not read appearance settings. The original file was preserved.");
            }
        } else {
            m_readable = false;
            m_error = file.errorString();
        }
    }
    qGuiApp->installEventFilter(this);
    connect(this, &Appearance::languageChanged, this, &Appearance::backupChanged);
    m_save.setInterval(200);
    m_save.setSingleShot(true);
    connect(&m_save, &QTimer::timeout, this, &Appearance::sync);
    connect(qGuiApp->styleHints(), &QStyleHints::colorSchemeChanged, this, [this] {
        if (m_mode == "system")
            emit themeChanged();
    });
}
Appearance::~Appearance() { sync(); }
bool Appearance::eventFilter(QObject *watched, QEvent *event) {
    if (watched == qGuiApp && event->type() == QEvent::LocaleChange && m_language == "system")
        emit languageChanged();
    return QObject::eventFilter(watched, event);
}
QString Appearance::resolveLanguage(const QString &preference, const QString &systemLanguage) {
    if (preference == "en" || preference == "zh-CN")
        return preference;
    return QLocale(systemLanguage).language() == QLocale::Chinese ? "zh-CN" : "en";
}
QString Appearance::uiLanguage() const {
    const auto system = QLocale::system();
    return resolveLanguage(m_language, system.uiLanguages().value(0, system.name()));
}
void Appearance::setUpdateChannel(const QString &channel) {
    if (channel == m_updateChannel || (channel != "stable" && channel != "preview"))
        return;
    m_updateChannel = channel;
    schedule();
    emit updateChannelChanged();
}
void Appearance::setLanguage(const QString &language) {
    if (language == m_language || !QStringList{"system", "zh-CN", "en"}.contains(language))
        return;
    m_language = language;
    schedule();
    emit languageChanged();
}
bool Appearance::dark() const {
    return m_mode == "dark" ||
           (m_mode == "system" && qGuiApp->styleHints()->colorScheme() == Qt::ColorScheme::Dark);
}
void Appearance::schedule() {
    m_dirty = true;
    m_save.start();
}
void Appearance::setThemeMode(const QString &mode) {
    if (!QStringList{"light", "dark", "system"}.contains(mode) || mode == m_mode)
        return;
    m_mode = mode;
    schedule();
    emit themeChanged();
}
void Appearance::setValue(const QString &key, const QVariant &value) {
    auto json = QJsonValue::fromVariant(value);
    if (key.isEmpty() || m_layout.value(key) == json)
        return;
    m_layout.insert(key, json);
    schedule();
    emit layoutChanged();
}
void Appearance::resetLayout() {
    m_layout = {};
    schedule();
    emit layoutChanged();
}
QString Appearance::profilePath() const {
    return QDir::toNativeSeparators(QFileInfo(m_path).absolutePath());
}
QUrl Appearance::profileFolder() const {
    return QUrl::fromLocalFile(QFileInfo(m_path).absolutePath());
}
QString Appearance::backupTime() const {
    const auto modified = QFileInfo(m_backupPath).lastModified();
    return modified.isValid() ? QLocale(uiLanguage()).toString(modified, QLocale::ShortFormat) : QString();
}
QJsonObject Appearance::preferences() const {
    return {{"theme", m_mode}, {"language", m_language}, {"updateChannel", m_updateChannel},
            {"layout", m_layout}};
}
bool Appearance::fail(const QString &message) {
    m_error = message;
    emit errorChanged();
    return false;
}
static QString writeJson(const QString &path, const QByteArray &bytes) {
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit())
        return file.errorString();
    return {};
}
bool Appearance::createBackup(bool replace) {
    if (!m_readable || !sync())
        return false;
    if (!save(preferences(), replace ? Operation::ReplaceBackup : Operation::Backup))
        return false;
    emit backupChanged();
    return true;
}
bool Appearance::restoreBackup() {
    QFile file(m_backupPath);
    if (!file.open(QIODevice::ReadOnly))
        return fail(file.errorString());
    auto snapshot = QJsonDocument::fromJson(file.readAll()).object();
    const auto mode = snapshot.value("theme").toString();
    const auto language = snapshot.value("language").toString();
    const auto channel = snapshot.value("updateChannel").toString();
    if (file.error() != QFile::NoError || snapshot.take("format") != "akrion.appearance/1" ||
        !QStringList{"light", "dark", "system"}.contains(mode) ||
        !QStringList{"system", "zh-CN", "en"}.contains(language) ||
        (channel != "stable" && channel != "preview") || !snapshot.value("layout").isObject())
        return fail(QT_TRANSLATE_NOOP("Status", "Invalid workbench backup."));
    if (!save(snapshot, Operation::Restore))
        return false;
    m_mode = mode;
    m_language = language;
    m_updateChannel = channel;
    m_layout = snapshot.value("layout").toObject();
    emit languageChanged();
    emit themeChanged();
    emit updateChannelChanged();
    emit layoutChanged();
    return true;
}
bool Appearance::sync() {
    return !m_dirty || save(preferences(), Operation::Save);
}
bool Appearance::save(const QJsonObject &values, Operation operation) {
    if (!m_readable && operation != Operation::Restore)
        return false;
    QLockFile lock(m_path + ".lock");
    if (!lock.tryLock())
        return fail(QT_TRANSLATE_NOOP("Status", "Settings are busy. Try again."));
    QFile current(m_path);
    QByteArray contents;
    if (current.exists()) {
        if (!current.open(QIODevice::ReadOnly))
            return fail(current.errorString());
        contents = current.readAll();
        if (current.error() != QFile::NoError)
            return fail(current.errorString());
        current.close();
        if (contents.isEmpty() && m_readable)
            return fail(QT_TRANSLATE_NOOP("Status", "Could not read appearance settings. The original file was preserved."));
    }
    if (contents != m_original)
        return fail(QT_TRANSLATE_NOOP("Status", "Settings changed on disk. Restart Akrion to reload them."));
    if (operation == Operation::Backup && QFile::exists(m_backupPath)) {
        emit backupChanged();
        return false;
    }
    if (operation == Operation::Backup || operation == Operation::ReplaceBackup) {
        auto snapshot = values;
        snapshot.insert("format", "akrion.appearance/1");
        const auto error = writeJson(m_backupPath, QJsonDocument(snapshot).toJson());
        if (!error.isEmpty())
            return fail(error);
        m_error.clear();
        emit errorChanged();
        return true;
    }
    if (!m_readable) {
        const auto suffix = QString::number(QDateTime::currentMSecsSinceEpoch());
        if (!current.copy(m_path + ".broken-" + suffix))
            return fail(current.errorString());
    }
    auto object = QJsonDocument::fromJson(contents).object();
    for (const auto &key : {"theme", "language", "updateChannel", "layout"})
        object.insert(key, values.value(key));
    const auto bytes = QJsonDocument(object).toJson();
    const auto error = writeJson(m_path, bytes);
    if (!error.isEmpty())
        return fail(error);
    m_readable = true;
    m_original = bytes;
    m_dirty = false;
    m_save.stop();
    if (!m_error.isEmpty()) {
        m_error.clear();
        emit errorChanged();
    }
    return true;
}
} // namespace akrion::gui
