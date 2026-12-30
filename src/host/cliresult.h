#pragma once
#include <QJsonDocument>
#include <QJsonObject>
#include <QTextStream>

namespace akrion::host {
inline int cliResult(const QString &command, int code, const QJsonValue &data, const QString &message = {}) {
    QJsonObject result{{"schema", "akrion.cli/1"}, {"command", command}, {"ok", code == 0}, {"data", data}};
    if (code)
        result.insert("exit_code", code);
    if (!message.isEmpty())
        result.insert("message", message);
    QTextStream(stdout) << QJsonDocument(result).toJson(QJsonDocument::Compact) << Qt::endl;
    return code;
}
} // namespace akrion::host
