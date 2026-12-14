#include "alarmrepository.h"

#include "databasemanager.h"

#include <QDateTime>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

AlarmRepository::AlarmRepository(DatabaseManager *db)
    : m_db(db)
{
}

bool AlarmRepository::insert(AlarmRecord &alarm, QString *error)
{
    if (!m_db || !m_db->isOpen()) {
        if (error)
            *error = QStringLiteral("数据库未打开");
        return false;
    }

    QSqlQuery query(m_db->database());
    query.prepare(QStringLiteral(
        "INSERT INTO alarms(device_id, room, level, code, message, value, threshold, ts,"
        " confirmed, note, closed, confirmed_at, closed_at)"
        " VALUES(?, ?, ?, ?, ?, ?, ?, ?, 0, '', 0, 0, 0)"));
    query.addBindValue(alarm.deviceId);
    query.addBindValue(alarm.room);
    query.addBindValue(alarm.level);
    query.addBindValue(alarm.code);
    query.addBindValue(alarm.message);
    query.addBindValue(alarm.value);
    query.addBindValue(alarm.threshold);
    query.addBindValue(alarm.ts);
    if (!query.exec()) {
        if (error)
            *error = query.lastError().text();
        return false;
    }
    alarm.id = query.lastInsertId().toInt();
    return true;
}

QVector<AlarmRecord> AlarmRepository::queryAll(int limit, QString *error) const
{
    QVector<AlarmRecord> result;
    if (!m_db || !m_db->isOpen()) {
        if (error)
            *error = QStringLiteral("数据库未打开");
        return result;
    }

    QSqlQuery query(m_db->database());
    query.prepare(QStringLiteral(
        "SELECT id, device_id, room, level, code, message, value, threshold, ts,"
        " confirmed, note, closed, confirmed_at, closed_at"
        " FROM alarms ORDER BY ts DESC LIMIT ?"));
    query.addBindValue(limit);
    if (!query.exec()) {
        if (error)
            *error = query.lastError().text();
        return result;
    }

    while (query.next()) {
        AlarmRecord alarm;
        alarm.id = query.value(0).toInt();
        alarm.deviceId = query.value(1).toString();
        alarm.room = query.value(2).toString();
        alarm.level = query.value(3).toString();
        alarm.code = query.value(4).toString();
        alarm.message = query.value(5).toString();
        alarm.value = query.value(6).toDouble();
        alarm.threshold = query.value(7).toDouble();
        alarm.ts = query.value(8).toLongLong();
        alarm.confirmed = query.value(9).toInt() != 0;
        alarm.note = query.value(10).toString();
        alarm.closed = query.value(11).toInt() != 0;
        alarm.confirmedAt = query.value(12).toLongLong();
        alarm.closedAt = query.value(13).toLongLong();
        result.append(alarm);
    }
    return result;
}

bool AlarmRepository::confirm(int id, const QString &note, QString *error)
{
    if (!m_db || !m_db->isOpen()) {
        if (error)
            *error = QStringLiteral("数据库未打开");
        return false;
    }
    QSqlQuery query(m_db->database());
    query.prepare(QStringLiteral(
        "UPDATE alarms SET confirmed = 1, note = ?, confirmed_at = ? WHERE id = ?"));
    query.addBindValue(note);
    query.addBindValue(QDateTime::currentMSecsSinceEpoch());
    query.addBindValue(id);
    if (!query.exec()) {
        if (error)
            *error = query.lastError().text();
        return false;
    }
    return true;
}

bool AlarmRepository::updateNote(int id, const QString &note, QString *error)
{
    if (!m_db || !m_db->isOpen()) {
        if (error)
            *error = QStringLiteral("数据库未打开");
        return false;
    }
    QSqlQuery query(m_db->database());
    query.prepare(QStringLiteral("UPDATE alarms SET note = ? WHERE id = ?"));
    query.addBindValue(note);
    query.addBindValue(id);
    if (!query.exec()) {
        if (error)
            *error = query.lastError().text();
        return false;
    }
    return true;
}

bool AlarmRepository::close(int id, QString *error)
{
    if (!m_db || !m_db->isOpen()) {
        if (error)
            *error = QStringLiteral("数据库未打开");
        return false;
    }
    QSqlQuery query(m_db->database());
    query.prepare(QStringLiteral(
        "UPDATE alarms SET closed = 1, closed_at = ? WHERE id = ?"));
    query.addBindValue(QDateTime::currentMSecsSinceEpoch());
    query.addBindValue(id);
    if (!query.exec()) {
        if (error)
            *error = query.lastError().text();
        return false;
    }
    return true;
}

int AlarmRepository::unconfirmedCount(QString *error) const
{
    if (!m_db || !m_db->isOpen()) {
        if (error)
            *error = QStringLiteral("数据库未打开");
        return 0;
    }
    QSqlQuery query(m_db->database());
    if (!query.exec(QStringLiteral("SELECT COUNT(*) FROM alarms WHERE confirmed = 0"))) {
        if (error)
            *error = query.lastError().text();
        return 0;
    }
    if (query.next())
        return query.value(0).toInt();
    return 0;
}
