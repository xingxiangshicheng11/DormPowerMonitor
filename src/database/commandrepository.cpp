#include "commandrepository.h"

#include "databasemanager.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

CommandRepository::CommandRepository(DatabaseManager *db)
    : m_db(db)
{
}

bool CommandRepository::insert(const QString &deviceId, const QString &command,
                               const QString &paramsJson, qint64 seq,
                               const QString &status, qint64 ts, QString *error)
{
    if (!m_db || !m_db->isOpen()) {
        if (error)
            *error = QStringLiteral("数据库未打开");
        return false;
    }
    QSqlQuery query(m_db->database());
    query.prepare(QStringLiteral(
        "INSERT INTO commands(device_id, command, params, seq, status, ts)"
        " VALUES(?, ?, ?, ?, ?, ?)"));
    query.addBindValue(deviceId);
    query.addBindValue(command);
    query.addBindValue(paramsJson);
    query.addBindValue(seq);
    query.addBindValue(status);
    query.addBindValue(ts);
    if (!query.exec()) {
        if (error)
            *error = query.lastError().text();
        return false;
    }
    return true;
}

bool CommandRepository::updateAck(const QString &deviceId, qint64 seq,
                                  const QString &status, const QString &result,
                                  const QString &errorText, qint64 ackTs, QString *error)
{
    if (!m_db || !m_db->isOpen()) {
        if (error)
            *error = QStringLiteral("数据库未打开");
        return false;
    }
    QSqlQuery query(m_db->database());
    query.prepare(QStringLiteral(
        "UPDATE commands SET status = ?, result = ?, error = ?, ack_ts = ?"
        " WHERE device_id = ? AND seq = ?"));
    query.addBindValue(status);
    query.addBindValue(result);
    query.addBindValue(errorText);
    query.addBindValue(ackTs);
    query.addBindValue(deviceId);
    query.addBindValue(seq);
    if (!query.exec()) {
        if (error)
            *error = query.lastError().text();
        return false;
    }
    return true;
}
