#include "appearance.h"
#include <QDir>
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
                m_layout = object.value("layout").toObject();
            } else {
                m_readable = false;
                m_error = "外观配置无法读取，原文件已保留";
            }
        } else {
            m_readable = false;
            m_error = file.errorString();
        }
    }
    m_save.setInterval(200);
    m_save.setSingleShot(true);
    connect(&m_save, &QTimer::timeout, this, &Appearance::sync);
    connect(qGuiApp->styleHints(), &QStyleHints::colorSchemeChanged, this, [this] {
        if (m_mode == "system")
            emit themeChanged();
    });
}
Appearance::~Appearance() { sync(); }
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
    auto bytes = QJsonDocument(QJsonObject{{"theme", m_mode}, {"layout", m_layout}}).toJson();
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
