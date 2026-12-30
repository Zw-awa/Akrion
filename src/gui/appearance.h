#pragma once
#include <QJsonObject>
#include <QObject>
#include <QTimer>
#include <QVariantMap>
#include <QUrl>
namespace akrion::gui {
class Appearance final : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString updateChannel READ updateChannel WRITE setUpdateChannel NOTIFY updateChannelChanged)
    Q_PROPERTY(QString language READ language WRITE setLanguage NOTIFY languageChanged)
    Q_PROPERTY(QString uiLanguage READ uiLanguage NOTIFY languageChanged)
    Q_PROPERTY(QString themeMode READ themeMode WRITE setThemeMode NOTIFY themeChanged)
    Q_PROPERTY(bool dark READ dark NOTIFY themeChanged)
    Q_PROPERTY(QVariantMap layout READ layout NOTIFY layoutChanged)
    Q_PROPERTY(QString profilePath READ profilePath CONSTANT)
    Q_PROPERTY(QUrl profileFolder READ profileFolder CONSTANT)
    Q_PROPERTY(QString backupTime READ backupTime NOTIFY backupChanged)
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)
  public:
    explicit Appearance(QString root, QObject *parent = nullptr);
    ~Appearance() override;
    QString updateChannel() const { return m_updateChannel; }
    void setUpdateChannel(const QString &channel);
    QString language() const { return m_language; }
    QString uiLanguage() const;
    static QString resolveLanguage(const QString &preference, const QString &systemLanguage);
    void setLanguage(const QString &language);
    QString themeMode() const { return m_mode; }
    bool dark() const;
    QVariantMap layout() const { return m_layout.toVariantMap(); }
    QString error() const { return m_error; }
    void setThemeMode(const QString &mode);
    Q_INVOKABLE void setValue(const QString &key, const QVariant &value);
    Q_INVOKABLE void resetLayout();
    QString profilePath() const;
    QUrl profileFolder() const;
    QString backupTime() const;
    Q_INVOKABLE void refreshBackup() { emit backupChanged(); }
    Q_INVOKABLE bool createBackup(bool replace = false);
    Q_INVOKABLE bool restoreBackup();
    Q_INVOKABLE bool sync();
  signals:
    void updateChannelChanged();
    void languageChanged();
    void themeChanged();
    void layoutChanged();
    void errorChanged();
    void backupChanged();

  private:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void schedule();
    QJsonObject preferences() const;
    enum class Operation { Save, Backup, ReplaceBackup, Restore };
    bool save(const QJsonObject &values, Operation operation);
    bool fail(const QString &message);
    QByteArray m_original;
    QString m_backupPath;
    QString m_updateChannel = "stable";
    QString m_language = "system";
    QString m_path, m_mode = "light", m_error;
    QJsonObject m_layout;
    QTimer m_save;
    bool m_dirty = false, m_readable = true;
};
} // namespace akrion::gui
