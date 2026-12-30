#include "plugin.h"
bool RecordsPlugin::start(akrion::sdk::Host &host, QString *) {
    recorder = std::make_unique<Recorder>(host);
    for (const auto &command : QStringList{"init", "record", "demo", "validate", "runs", "replay",
                                           "export", "pack", "unpack"})
        if (!host.addCommand(command, [this, &host](const QStringList &args) {
                return recordsCommand(host, *recorder, args);
            }))
            return false;
    if (host.gui())
        return host.addPanel({"recording", QT_TRANSLATE_NOOP("Panels", "Record and replay"), "record", akrion::sdk::PanelLocation::Tool,
                              30, QUrl::fromLocalFile(host.packagePath() + "/Panel.qml"),
                              recorder.get(), "recording", QT_TRANSLATE_NOOP("Panels", "REC"), QT_TRANSLATE_NOOP("Panels", "Ready")});
    return true;
}
