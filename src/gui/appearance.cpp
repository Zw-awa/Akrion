#include "appearance.h"
#include <QDir>
#include <QEvent>
#include <QLocale>
#include <QFile>
#include <QGuiApplication>
#include <QJsonDocument>
#include <QSaveFile>
#include <QStyleHints>
namespace akrion::gui {
Appearance::Appearance(QString root, QObject *parent)
    : QObject(parent), m_path(root + "/appearance.json") {
    QDir().mkpath(root);
    QFile file(m_path);
    if (file.exists()) {
        QJsonParseError parse;
        if (file.open(QIODevice::ReadOnly)) {
            auto doc = QJsonDocument::fromJson(file.readAll(), &parse);
            if (parse.error == QJsonParseError::NoError && doc.isObject()) {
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
bool Appearance::sync() {
    if (!m_dirty)
        return true;
    if (!m_readable)
        return false;
    QSaveFile file(m_path);
    auto bytes = QJsonDocument(QJsonObject{{"theme", m_mode}, {"language", m_language},
                                         {"updateChannel", m_updateChannel},
                                         {"layout", m_layout}}).toJson();
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit()) {
        m_error = file.errorString();
        emit errorChanged();
        return false;
    }
    m_dirty = false;
    m_save.stop();
    if (!m_error.isEmpty()) {
        m_error.clear();
        emit errorChanged();
    }
    return true;
}
} // namespace akrion::gui
