#include "devicerepository.h"

#include "databasemanager.h"

#include <QDateTime>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

DeviceRepository::DeviceRepository(DatabaseManager *db)
    : m_db(db)
{
}

bool DeviceRepository::upsertDevice(const DeviceInfo &device, QString *error)
{
    if (!m_db || !m_db->isOpen()) {
        if (error)
            *error = QStringLiteral("数据库未打开");
        return false;
    }

    QSqlDatabase db = m_db->database();
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    const qint64 lastSeen = device.lastSeen.isValid()
                                ? device.lastSeen.toMSecsSinceEpoch()
                                : now;

    QSqlQuery update(db);
    update.prepare(QStringLiteral(
        "UPDATE devices SET room = ?, online = ?, last_seen = ?, updated_at = ?"
        " WHERE device_id = ?"));
    update.addBindValue(device.room);
    update.addBindValue(device.online ? 1 : 0);
    update.addBindValue(lastSeen);
    update.addBindValue(now);
    update.addBindValue(device.deviceId);
    if (!update.exec()) {
        if (error)
            *error = update.lastError().text();
        return false;
    }
    if (update.numRowsAffected() > 0)
        return true;

    QSqlQuery insert(db);
    insert.prepare(QStringLiteral(
        "INSERT INTO devices(device_id, room, type, online, last_seen, created_at, updated_at)"
        " VALUES(?, ?, 'meter', ?, ?, ?, ?)"));
    insert.addBindValue(device.deviceId);
    insert.addBindValue(device.room);
    insert.addBindValue(device.online ? 1 : 0);
    insert.addBindValue(lastSeen);
    insert.addBindValue(now);
    insert.addBindValue(now);
    if (!insert.exec()) {
        if (error)
            *error = insert.lastError().text();
        return false;
    }
    return true;
}

QVector<DeviceInfo> DeviceRepository::loadDevices(QString *error) const
{
    QVector<DeviceInfo> result;
    if (!m_db || !m_db->isOpen()) {
        if (error)
            *error = QStringLiteral("数据库未打开");
        return result;
    }

    QSqlQuery query(m_db->database());
    if (!query.exec(QStringLiteral(
            "SELECT device_id, room, online, last_seen FROM devices ORDER BY device_id"))) {
        if (error)
            *error = query.lastError().text();
        return result;
    }

    while (query.next()) {
        DeviceInfo device;
        device.deviceId = query.value(0).toString();
        device.room = query.value(1).toString();
        device.online = query.value(2).toInt() != 0;
        const qint64 lastSeen = query.value(3).toLongLong();
        if (lastSeen > 0)
            device.lastSeen = QDateTime::fromMSecsSinceEpoch(lastSeen);
        result.append(device);
    }
    return result;
}
