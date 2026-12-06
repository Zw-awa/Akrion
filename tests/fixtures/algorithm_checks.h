#pragma once
#include <akrion/plugin.hpp>
#include <QJsonArray>
#include <QJsonDocument>
#include <QTextStream>

inline int checkAlgorithmSource(akrion::sdk::Host &host) {
    if (!host.sources().contains("akrion.demo"))
        return 1;
    auto readFrame = [](akrion::sdk::Source &source, int timeout, QJsonObject *frame) {
        const auto result = source.read(timeout);
        if (result.status != akrion::sdk::ReadStatus::Data)
            return false;
        const auto document = QJsonDocument::fromJson(result.bytes.trimmed());
        if (!document.isObject())
            return false;
        *frame = document.object();
        return true;
    };
    const QJsonObject simple{{"input", "step"}, {"noise", "none"}, {"algorithm", "p_control"}};
    auto first = host.createSource("akrion.demo");
    auto second = host.createSource("akrion.demo");
    QString error;
    if (!first || !second || !first->open(simple, &error) || !second->open(simple, &error))
        return 2;
    const auto effective = first->configuration();
    if (effective.value("schema") != "akrion.config/1" ||
        effective.value("timing").toObject().value("algorithm_period_us").toInteger() != 1000 ||
        effective.value("timing").toObject().value("emit_period_us").toInteger() != 10000 ||
        effective.value("channels").toArray().isEmpty())
        return 3;
    for (int index = 0; index < 3; ++index) {
        QJsonObject left, right;
        if (!readFrame(*first, 30, &left) || !readFrame(*second, 30, &right) || left != right)
            return 4;
        if (left.value("seq").toInteger() != index || left.value("emit_tick").toInteger() != index ||
            left.value("device_time_us").toInteger() != index * 10000 ||
            left.value("values").toObject().isEmpty() || left.value("channels").toArray().isEmpty())
            return 5;
    }
    first->close();
    second->close();
    for (const auto &algorithm : {"pid", "passthrough", "median_filter", "disabled"}) {
        auto source = host.createSource("akrion.demo");
        QJsonObject config = simple;
        config.insert("algorithm", algorithm);
        QJsonObject frame;
        if (!source || !source->open(config, &error) || !readFrame(*source, 20, &frame))
            return 6;
        if (algorithm == QStringLiteral("disabled") && frame.value("algo_enabled").toBool(true))
            return 7;
        source->close();
    }
    auto invalid = host.createSource("akrion.demo");
    if (!invalid || invalid->open({{"input", "missing-component"}}, &error) ||
        !error.contains("missing or has the wrong kind"))
        return 8;
    QJsonObject excessive = effective;
    auto timing = excessive.value("timing").toObject();
    timing.insert("algorithm_period_us", 1);
    timing.insert("emit_period_us", 100001);
    excessive.insert("timing", timing);
    invalid = host.createSource("akrion.demo");
    error.clear();
    if (!invalid || invalid->open(excessive, &error) ||
        error != "Demo timing exceeds supported processing budget")
        return 9;
    return 0;
}
