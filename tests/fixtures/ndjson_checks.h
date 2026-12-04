#pragma once
#include <akrion/plugin.hpp>
#include <QTextStream>
#include <stdexcept>

// Exercise the real decoder through the host's public byte/frame/event interfaces.
inline int checkNdjsonStream(akrion::sdk::Host &host) {
    struct Observations {
        QVector<QJsonObject> frames, errors;
        QByteArray raw;
    };
    auto observed = std::make_shared<Observations>();
    host.onRaw([observed](const QByteArray &bytes, quint64, QString *) {
        observed->raw += bytes;
        return true;
    });
    host.onFrame([observed](const QJsonObject &frame, QString *) {
        observed->frames.append(frame);
        return true;
    });
    host.onEvent([observed](const QJsonObject &event) {
        if (event.value("type") == "parse_error")
            observed->errors.append(event);
    });
    auto require = [](bool ok, const char *message) {
        if (!ok)
            throw std::runtime_error(message);
    };
    const QByteArray frame = R"({"schema":"akrion.frame/1","device_time_us":20000,"algo_tick":20,"emit_tick":1,"seq":1,"algo_id":1,"algo_enabled":true,"values":{"target":1.0,"actual":0.82}})";
    QString error;
    try {
        require(host.beginStream("akrion.ndjson", {}, &error), "Decoder service unavailable");
        require(host.ingest(frame.left(17), 100, &error), "Partial frame rejected");
        require(observed->frames.isEmpty() && observed->errors.isEmpty(), "Partial line decoded too early");
        const QByteArray tail = frame.mid(17) + "\r\n\n{bad}\n" + frame + "\n";
        require(host.ingest(tail, 200, &error), "Chunk delivery failed");
        require(observed->frames.size() == 2, "Decoder did not recover after malformed JSON");
        const auto first = observed->frames.first();
        require(first.value("device_time_us").toInteger() == 20000 &&
                    first.value("host_receive_time_us").toInteger() == 200 &&
                    first.value("seq").toInteger() == 1 &&
                    first.value("values").toObject().value("actual").toDouble() == 0.82,
                "Frame fields or receive timestamp changed");
        require(observed->errors.size() == 1, "Expected one malformed-record diagnostic");
        const auto invalid = observed->errors.first();
        require(invalid.value("code") == "invalid_frame" && invalid.value("line").toInteger() == 3 &&
                    invalid.value("byte_offset").toInteger() == frame.size() + 3 &&
                    !invalid.value("message").toString().isEmpty(),
                "Malformed-record diagnostic lost its location or explanation");
        require(host.ingest(frame, 300, &error), "Final incomplete line rejected before stream end");
        host.endStream();
        require(observed->frames.size() == 2 && observed->errors.size() == 2 &&
                    observed->errors.last().value("code") == "truncated_line" &&
                    observed->errors.last().value("line").toInteger() == 5,
                "Missing final newline must produce a truncation diagnostic");
        require(observed->raw == frame.left(17) + tail + frame, "Raw bytes were lost or altered");

        *observed = {};
        require(host.beginStream("akrion.ndjson", {}, &error), "Decoder did not restart");
        for (int i = 0; i < 17; ++i)
            require(host.ingest(QByteArray(65536, 'x'), 400, &error), "Bounded chunk rejected");
        require(observed->errors.size() == 1 &&
                    observed->errors.first().value("code") == "line_too_long",
                "Oversized line must produce one explicit diagnostic");
        require(host.ingest("\n" + frame + "\n", 500, &error), "Recovery chunk rejected");
        host.endStream();
        require(observed->frames.size() == 1 && observed->errors.size() == 1,
                "Oversized line must not prevent the next valid frame");
    } catch (const std::exception &failure) {
        host.endStream();
        QTextStream(stderr) << failure.what() << ": " << error << Qt::endl;
        return 1;
    }
    return 0;
}
