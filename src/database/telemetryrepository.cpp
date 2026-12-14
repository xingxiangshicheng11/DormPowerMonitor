#include "telemetryrepository.h"

#include "databasemanager.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

TelemetryRepository::TelemetryRepository(DatabaseManager *db)
    : m_db(db)
{
}

bool TelemetryRepository::insert(const QString &deviceId, const QString &room, qint64 ts,
                                 double voltage, double current, double power, double energy,
                                 QString *error)
{
    if (!m_db || !m_db->isOpen()) {
        if (error)
            *error = QStringLiteral("数据库未打开");
        return false;
    }

    QSqlQuery query(m_db->database());
    query.prepare(QStringLiteral(
        "INSERT INTO telemetry(device_id, room, ts, voltage, current, power, energy)"
        " VALUES(?, ?, ?, ?, ?, ?, ?)"));
    query.addBindValue(deviceId);
    query.addBindValue(room);
    query.addBindValue(ts);
    query.addBindValue(voltage);
    query.addBindValue(current);
    query.addBindValue(power);
    query.addBindValue(energy);
    if (!query.exec()) {
        if (error)
            *error = query.lastError().text();
        return false;
    }
    return true;
}

QVector<TelemetryRecord> TelemetryRepository::query(const QString &room,
                                                    qint64 startMs, qint64 endMs,
                                                    int limit, QString *error) const
{
    QVector<TelemetryRecord> result;
    if (!m_db || !m_db->isOpen()) {
        if (error)
            *error = QStringLiteral("数据库未打开");
        return result;
    }

    QString sql = QStringLiteral(
        "SELECT id, device_id, room, ts, voltage, current, power, energy"
        " FROM telemetry WHERE ts >= ? AND ts <= ?");
    if (!room.isEmpty())
        sql += QStringLiteral(" AND room = ?");
    sql += QStringLiteral(" ORDER BY ts DESC LIMIT ?");

    QSqlQuery query(m_db->database());
    query.prepare(sql);
    query.addBindValue(startMs);
    query.addBindValue(endMs);
    if (!room.isEmpty())
        query.addBindValue(room);
    query.addBindValue(limit);

    if (!query.exec()) {
        if (error)
            *error = query.lastError().text();
        return result;
    }

    while (query.next()) {
        TelemetryRecord record;
        record.id = query.value(0).toInt();
        record.deviceId = query.value(1).toString();
        record.room = query.value(2).toString();
        record.ts = query.value(3).toLongLong();
        record.voltage = query.value(4).toDouble();
        record.current = query.value(5).toDouble();
        record.power = query.value(6).toDouble();
        record.energy = query.value(7).toDouble();
        result.append(record);
    }
    return result;
}

QStringList TelemetryRepository::distinctRooms(QString *error) const
{
    QStringList rooms;
    if (!m_db || !m_db->isOpen()) {
        if (error)
            *error = QStringLiteral("数据库未打开");
        return rooms;
    }

    QSqlQuery query(m_db->database());
    if (!query.exec(QStringLiteral(
            "SELECT DISTINCT room FROM telemetry WHERE room IS NOT NULL AND room <> ''"
            " ORDER BY room"))) {
        if (error)
            *error = query.lastError().text();
        return rooms;
    }
    while (query.next())
        rooms.append(query.value(0).toString());
    return rooms;
}

QVector<RoomRankRecord> TelemetryRepository::roomRanking(qint64 startMs, qint64 endMs,
                                                         int limit, QString *error) const
{
    QVector<RoomRankRecord> result;
    if (!m_db || !m_db->isOpen()) {
        if (error)
            *error = QStringLiteral("数据库未打开");
        return result;
    }

    QSqlQuery query(m_db->database());
    query.prepare(QStringLiteral(
        "SELECT room, AVG(power), MAX(energy), COUNT(*) FROM telemetry"
        " WHERE ts >= ? AND ts <= ? AND room IS NOT NULL AND room <> ''"
        " GROUP BY room ORDER BY AVG(power) DESC LIMIT ?"));
    query.addBindValue(startMs);
    query.addBindValue(endMs);
    query.addBindValue(limit);
    if (!query.exec()) {
        if (error)
            *error = query.lastError().text();
        return result;
    }

    while (query.next()) {
        RoomRankRecord record;
        record.room = query.value(0).toString();
        record.avgPower = query.value(1).toDouble();
        record.maxEnergy = query.value(2).toDouble();
        record.samples = query.value(3).toInt();
        result.append(record);
    }
    return result;
}
