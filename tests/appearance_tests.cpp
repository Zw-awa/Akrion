#include "gui/appearance.h"
#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QJsonDocument>
#include <QStyleHints>
#include <QTemporaryDir>
#include <QTextStream>
using akrion::gui::Appearance;
int main(int argc, char **argv) {
    QGuiApplication app(argc, argv);
    QTemporaryDir home;
    if (Appearance::resolveLanguage("system", "zh-Hans-CN") != "zh-CN" ||
        Appearance::resolveLanguage("system", "en-GB") != "en" ||
        Appearance::resolveLanguage("system", "fr-FR") != "en" ||
        Appearance::resolveLanguage("en", "zh-CN") != "en" ||
        Appearance::resolveLanguage("zh-CN", "en-US") != "zh-CN")
        return 10;
    {
        Appearance preferences(home.path());
        if (preferences.themeMode() != "light" || preferences.dark())
            return 1;
        if (preferences.language() != "system" || preferences.updateChannel() != "stable")
            return 11;
        preferences.setUpdateChannel("preview");
        preferences.setUpdateChannel("unknown");
        preferences.setLanguage("zh-CN");
        preferences.setLanguage("unsupported");
        preferences.setThemeMode("dark");
        preferences.setValue("sidebarWidth", 312);
        preferences.setValue("selectedTool", "akrion.records/recording");
        preferences.setValue("akrion.waveform/plot/channelsOpen", false);
        if (!preferences.dark() || !preferences.sync())
            return 2;
    }
    {
        Appearance preferences(home.path());
        if (preferences.language() != "zh-CN" || preferences.themeMode() != "dark" ||
            preferences.layout().value("sidebarWidth") != 312 ||
            preferences.layout().value("akrion.waveform/plot/channelsOpen").toBool())
            return 3;
        preferences.setThemeMode("system");
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
        app.styleHints()->setColorScheme(Qt::ColorScheme::Dark);
        if (preferences.dark() != (app.styleHints()->colorScheme() == Qt::ColorScheme::Dark))
            return 4;
        app.styleHints()->setColorScheme(Qt::ColorScheme::Light);
        if (preferences.dark() != (app.styleHints()->colorScheme() == Qt::ColorScheme::Dark))
            return 5;
#endif
        preferences.resetLayout();
        if (preferences.updateChannel() != "preview" || preferences.language() != "zh-CN" ||
            !preferences.layout().isEmpty() || preferences.themeMode() != "system" ||
            !preferences.sync())
            return 6;
    }
    {
        QFile profile(home.filePath("appearance.json"));
        if (!profile.open(QIODevice::WriteOnly))
            return 12;
        profile.write(R"({"future":{"keep":1},"language":"en"})");
        profile.close();
        Appearance first(home.path()), second(home.path());
        first.setValue("sidebarWidth", 341);
        first.setUpdateChannel("preview");
        first.setThemeMode("dark");
        if (!first.createBackup() || first.backupTime().isEmpty())
            return 13;
        second.setLanguage("zh-CN");
        if (second.createBackup(true) || second.sync() || second.error().isEmpty() || second.restoreBackup())
            return 14;
        first.setLanguage("zh-CN");
        first.resetLayout();
        first.setThemeMode("light");
        first.setUpdateChannel("stable");
        if (!first.sync() || !first.restoreBackup() || first.language() != "en" ||
            first.themeMode() != "dark" || first.updateChannel() != "preview" ||
            first.layout().value("sidebarWidth") != 341)
            return 15;
        if (!profile.open(QIODevice::ReadOnly) ||
            QJsonDocument::fromJson(profile.readAll()).object().value("future").toObject().value("keep") != 1)
            return 16;
        QFile backup(home.filePath("appearance.backup.json"));
        if (!backup.open(QIODevice::WriteOnly))
            return 17;
        backup.write(R"({"format":"akrion.appearance/1","language":"zh-CN"})");
        backup.close();
        if (first.restoreBackup() || first.language() != "en" || first.error().isEmpty())
            return 18;
        if (!first.createBackup(true))
            return 19;
    }
    QFile corrupt(home.path() + "/appearance.json");
    if (!corrupt.open(QIODevice::WriteOnly))
        return 7;
    corrupt.write("{invalid");
    corrupt.close();
    {
        Appearance preferences(home.path());
        preferences.setThemeMode("dark");
        if (preferences.error().isEmpty() || preferences.sync())
            return 8;
    }
    corrupt.open(QIODevice::ReadOnly);
    if (corrupt.readAll() != "{invalid")
        return 9;
    corrupt.close();
    {
        Appearance preferences(home.path());
        if (!preferences.restoreBackup() || !preferences.error().isEmpty() ||
            preferences.language() != "en" || preferences.themeMode() != "dark")
            return 20;
        const auto copies = QDir(home.path()).entryList({"appearance.json.broken-*"});
        if (copies.size() != 1)
            return 21;
        QFile original(home.filePath(copies.first()));
        if (!original.open(QIODevice::ReadOnly) || original.readAll() != "{invalid")
            return 22;
    }
    QTextStream(stdout)
        << "Theme persistence, system theme, layout reset and corrupt-file preservation passed\n";
    return 0;
}
