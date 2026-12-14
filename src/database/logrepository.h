#ifndef LOGREPOSITORY_H
#define LOGREPOSITORY_H

#include <QString>

class DatabaseManager;

class LogRepository
{
public:
    explicit LogRepository(DatabaseManager *db);

    bool insert(qint64 ts, const QString &direction, const QString &deviceId,
                const QString &raw, bool parsedOk = true, QString *error = nullptr);

private:
    DatabaseManager *m_db = nullptr;
};

#endif // LOGREPOSITORY_H
