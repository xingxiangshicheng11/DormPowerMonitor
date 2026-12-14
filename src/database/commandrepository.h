#ifndef COMMANDREPOSITORY_H
#define COMMANDREPOSITORY_H

#include <QString>

class DatabaseManager;

class CommandRepository
{
public:
    explicit CommandRepository(DatabaseManager *db);

    bool insert(const QString &deviceId, const QString &command,
                const QString &paramsJson, qint64 seq, const QString &status,
                qint64 ts, QString *error = nullptr);

    bool updateAck(const QString &deviceId, qint64 seq, const QString &status,
                   const QString &result, const QString &errorText,
                   qint64 ackTs, QString *error = nullptr);

private:
    DatabaseManager *m_db = nullptr;
};

#endif // COMMANDREPOSITORY_H
