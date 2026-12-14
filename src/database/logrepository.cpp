#include "logrepository.h"

#include "databasemanager.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

LogRepository::LogRepository(DatabaseManager *db)
    : m_db(db)
{
}

bool LogRepository::insert(qint64 ts, const QString &direction, const QString &deviceId,
                           const QString &raw, bool parsedOk, QString *error)
{
    if (!m_db || !m_db->isOpen()) {
        if (error)
            *error = QStringLiteral("数据库未打开");
        return false;
    }
    QSqlQuery query(m_db->database());
    query.prepare(QStringLiteral(
        "INSERT INTO logs(ts, direction, device_id, raw, parsed_ok) VALUES(?, ?, ?, ?, ?)"));
    query.addBindValue(ts);
    query.addBindValue(direction);
    query.addBindValue(deviceId);
    query.addBindValue(raw);
    query.addBindValue(parsedOk ? 1 : 0);
    if (!query.exec()) {
        if (error)
            *error = query.lastError().text();
        return false;
    }
    return true;
}
