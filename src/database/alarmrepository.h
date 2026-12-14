#ifndef ALARMREPOSITORY_H
#define ALARMREPOSITORY_H

#include <QString>
#include <QVector>

class DatabaseManager;

struct AlarmRecord
{
    int id = -1;
    QString deviceId;
    QString room;
    QString level;
    QString code;
    QString message;
    double value = 0.0;
    double threshold = 0.0;
    qint64 ts = 0;
    bool confirmed = false;
    QString note;
    bool closed = false;
    qint64 confirmedAt = 0;
    qint64 closedAt = 0;
};

class AlarmRepository
{
public:
    explicit AlarmRepository(DatabaseManager *db);

    bool insert(AlarmRecord &alarm, QString *error = nullptr);
    QVector<AlarmRecord> queryAll(int limit = 500, QString *error = nullptr) const;
    bool confirm(int id, const QString &note, QString *error = nullptr);
    bool updateNote(int id, const QString &note, QString *error = nullptr);
    bool close(int id, QString *error = nullptr);
    int unconfirmedCount(QString *error = nullptr) const;

private:
    DatabaseManager *m_db = nullptr;
};

#endif // ALARMREPOSITORY_H
