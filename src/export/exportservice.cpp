#include "exportservice.h"

#include <QDateTime>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTextStream>

namespace {

QString formatTime(qint64 ms)
{
    return QDateTime::fromMSecsSinceEpoch(ms)
        .toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"));
}

} // namespace

bool ExportService::exportCsv(const QString &filePath,
                              const QVector<TelemetryRecord> &records,
                              QString *error)
{
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        if (error)
            *error = file.errorString();
        return false;
    }

    QTextStream out(&file);
    out.setCodec("UTF-8");
    out << QChar(0xFEFF); // UTF-8 BOM，便于 Excel 正确显示中文
    out << QStringLiteral("时间,设备ID,房间,电压(V),电流(A),功率(W),电量(kWh)\n");

    for (const TelemetryRecord &record : records) {
        out << formatTime(record.ts) << ','
            << record.deviceId << ','
            << record.room << ','
            << QString::number(record.voltage, 'f', 2) << ','
            << QString::number(record.current, 'f', 3) << ','
            << QString::number(record.power, 'f', 2) << ','
            << QString::number(record.energy, 'f', 3) << '\n';
    }
    out.flush();
    file.close();
    return true;
}

bool ExportService::exportJson(const QString &filePath,
                               const QVector<TelemetryRecord> &records,
                               QString *error)
{
    QJsonArray array;
    for (const TelemetryRecord &record : records) {
        QJsonObject object;
        object[QStringLiteral("time")] = formatTime(record.ts);
        object[QStringLiteral("timestamp")] = static_cast<double>(record.ts);
        object[QStringLiteral("device_id")] = record.deviceId;
        object[QStringLiteral("room")] = record.room;
        object[QStringLiteral("voltage")] = record.voltage;
        object[QStringLiteral("current")] = record.current;
        object[QStringLiteral("power")] = record.power;
        object[QStringLiteral("energy")] = record.energy;
        array.append(object);
    }

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        if (error)
            *error = file.errorString();
        return false;
    }
    const QJsonDocument doc(array);
    file.write(doc.toJson(QJsonDocument::Indented));
    file.close();
    return true;
}
