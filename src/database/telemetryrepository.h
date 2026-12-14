#ifndef TELEMETRYREPOSITORY_H
#define TELEMETRYREPOSITORY_H

#include <QString>
#include <QStringList>
#include <QVector>

class DatabaseManager;

struct TelemetryRecord
{
    int id = 0;
    QString deviceId;
    QString room;
    qint64 ts = 0;
    double voltage = 0.0;
    double current = 0.0;
    double power = 0.0;
    double energy = 0.0;
};

struct RoomRankRecord
{
    QString room;
    double avgPower = 0.0;
    double maxEnergy = 0.0;
    int samples = 0;
};

class TelemetryRepository
{
public:
    explicit TelemetryRepository(DatabaseManager *db);

    bool insert(const QString &deviceId, const QString &room, qint64 ts,
                double voltage, double current, double power, double energy,
                QString *error = nullptr);

    QVector<TelemetryRecord> query(const QString &room, qint64 startMs, qint64 endMs,
                                   int limit = 500, QString *error = nullptr) const;

    QStringList distinctRooms(QString *error = nullptr) const;

    QVector<RoomRankRecord> roomRanking(qint64 startMs, qint64 endMs,
                                        int limit = 10, QString *error = nullptr) const;

private:
    DatabaseManager *m_db = nullptr;
};

#endif // TELEMETRYREPOSITORY_H
