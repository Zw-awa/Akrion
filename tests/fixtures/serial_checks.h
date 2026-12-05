#pragma once
#include <akrion/plugin.hpp>
#include <QTemporaryDir>
#include <QTextStream>

// Deliberately never open an enumerated device; hardware acceptance is separate.
inline int checkSerialSource(akrion::sdk::Host &host) {
    if (!host.sources().contains("akrion.serial"))
        return 1;
    const QVector<QJsonObject> invalid{
        {{"baud", 0}}, {{"baud_rate", -1}}, {{"data_bits", 4}}, {{"data_bits", 9}},
        {{"parity", "invalid"}}, {{"stop_bits", "invalid"}}, {{"flow_control", "invalid"}}
    };
    for (const auto &config : invalid) {
        for (bool nested : {false, true}) {
            auto source = host.createSource("akrion.serial");
            QString error;
            if (!source || source->open(nested ? QJsonObject{{"serial", config}} : config, &error) ||
                error != "Invalid serial settings") {
                QTextStream(stderr) << "Invalid configuration was not rejected: " << error << Qt::endl;
                return 2;
            }
        }
    }
    QTemporaryDir directory;
    if (!directory.isValid())
        return 3;
    for (bool nested : {false, true}) {
        auto source = host.createSource("akrion.serial");
        const QJsonObject config{{nested ? "port_name" : "port", directory.path() + "/missing-port"},
                                 {nested ? "baud_rate" : "baud", 115200}};
        QString error;
        if (!source || source->open(nested ? QJsonObject{{"serial", config}} : config, &error) ||
            error.isEmpty() || error == "Invalid serial settings")
            return 4;
    }
    return 0;
}
