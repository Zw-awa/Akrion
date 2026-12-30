#include "gui/appearance.h"
#include <QFile>
#include <QGuiApplication>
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
    QTextStream(stdout)
        << "Theme persistence, system theme, layout reset and corrupt-file preservation passed\n";
    return 0;
}
