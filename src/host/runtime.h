#pragma once
#include "updates.h"
#include <QJsonArray>
#include <QMap>
#include <QPluginLoader>
#include <QVariantList>
#include <akrion/plugin.hpp>
#include <map>
#include <vector>

namespace akrion::host {
class Context;
class Runtime final : public QObject {
    Q_OBJECT
    Q_PROPERTY(Updates *updates READ updates CONSTANT)
    Q_PROPERTY(QVariantList plugins READ plugins NOTIFY changed)
    Q_PROPERTY(QVariantList panels READ panels NOTIFY panelsChanged)
    Q_PROPERTY(QString message READ message NOTIFY changed)
    Q_PROPERTY(bool pending READ pending NOTIFY changed)
  public:
    Runtime(bool gui, QString root, QString defaults, QObject *parent = nullptr);
    ~Runtime() override;
    Updates *updates() { return &m_updates; }
    bool initialize(bool safe = false);
    void shutdown();
    QVariantList plugins() const;
    QVariantList panels() const;
    QString message() const { return m_message; }
    bool pending() const { return m_pending; }
    Q_INVOKABLE bool updatePlugin(const QString &id, const QString &directory);
    Q_INVOKABLE bool rollbackPlugin(const QString &id);
    Q_INVOKABLE bool install(const QString &directory);
    Q_INVOKABLE bool setEnabled(const QString &id, bool enabled, bool cascade = false);
    Q_INVOKABLE bool uninstall(const QString &id, bool cascade = false);
    Q_INVOKABLE bool restoreDefaults();
    Q_INVOKABLE QStringList dependents(const QString &id) const;
    QStringList commands() const;
    int execute(const QStringList &args, bool headless = false);
    int manage(const QStringList &args, bool headless = false);
    static QString defaultRoot();
    static QString defaultBundles();
    static QString buildId();
    static QString platform();
  signals:
    void changed();
    void panelsChanged();

  private:
    friend class Context;
    struct Entry {
        QJsonObject manifest;
        QString path, error;
        bool enabled = true, active = false;
        std::unique_ptr<QPluginLoader> loader;
        sdk::Plugin *plugin = nullptr;
        std::unique_ptr<Context> context;
    };
    template <class T> struct Owned {
        QString owner;
        T value;
    };
    bool readManifest(const QString &, QJsonObject *, QString *) const;
    bool saveState();
    bool validateGraph(const QJsonObject &, QString *, const QStringList &roots = {}) const;
    bool syncBundles(bool refresh, QStringList *staged);
    bool activate(const QString &, QStringList &);
    void clearOwner(const QString &);
    bool fail(const QString &);
    bool publish(const QJsonObject &, QString *);
    void event(const QJsonObject &);
    bool copyPackage(const QString &, QString *destination, QString *error);
    bool replaceManual(const QString &id, const QString &path, bool rollback);
    Updates m_updates;
    bool m_gui, m_pending = false;
    QString m_root, m_defaults, m_message, m_streamOwner;
    QJsonObject m_state;
    QJsonObject m_savedState;
    bool m_initializing = false;
    std::map<QString, std::unique_ptr<Entry>> m_entries;
    QStringList m_order;
    std::map<QString, Owned<sdk::Command>> m_commands;
    std::map<QString, Owned<QObject *>> m_services;
    std::map<QString, Owned<std::function<std::unique_ptr<sdk::Decoder>()>>> m_decoders;
    std::map<QString, Owned<std::function<std::unique_ptr<sdk::Source>()>>> m_sources;
    std::vector<Owned<sdk::FrameSink>> m_frames;
    std::vector<Owned<sdk::RawSink>> m_raw;
    std::vector<Owned<sdk::EventSink>> m_events;
    std::vector<Owned<QVariantMap>> m_panels;
    std::unique_ptr<sdk::Decoder> m_decoder;
};
} // namespace akrion::host
