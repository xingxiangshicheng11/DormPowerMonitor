#include "statisticsservice.h"

#include "database/telemetryrepository.h"

#include <QHash>

QStringList StatisticsService::periodOrder()
{
    return {QStringLiteral("峰"), QStringLiteral("平"), QStringLiteral("谷")};
}

// 时段划分（本地时间）：
//   峰：08:00-11:00、18:00-22:00
//   平：07:00-08:00、11:00-18:00、22:00-23:00
//   谷：23:00-次日 07:00
QString StatisticsService::periodForHour(int hour)
{
    if (hour >= 23 || hour < 7)
        return QStringLiteral("谷");
    if ((hour >= 8 && hour < 11) || (hour >= 18 && hour < 22))
        return QStringLiteral("峰");
    return QStringLiteral("平");
}

StatisticsService::StatisticsService(TelemetryRepository *repo, QObject *parent)
    : QObject(parent)
    , m_repo(repo)
{
}

QVector<TimeOfUseStat> StatisticsService::timeOfUseStats(const QDateTime &start,
                                                         const QDateTime &end,
                                                         QString *error) const
{
    QVector<TimeOfUseStat> result;
    const QStringList order = periodOrder();
    for (const QString &period : order) {
        TimeOfUseStat stat;
        stat.period = period;
        result.append(stat);
    }

    if (!m_repo) {
        if (error)
            *error = QStringLiteral("数据库未初始化");
        return result;
    }

    const QVector<TelemetryRecord> records =
        m_repo->query(QString(), start.toMSecsSinceEpoch(), end.toMSecsSinceEpoch(),
                      20000, error);
    if (error && !error->isEmpty())
        return result;

    // query 返回按时间倒序，反转后按时间正序累计电量差
    QHash<QString, double> lastEnergy;
    double sumPower[3] = {0.0, 0.0, 0.0};

    for (int i = records.size() - 1; i >= 0; --i) {
        const TelemetryRecord &record = records.at(i);
        const int hour = QDateTime::fromMSecsSinceEpoch(record.ts).time().hour();
        const int idx = order.indexOf(periodForHour(hour));
        if (idx < 0)
            continue;

        TimeOfUseStat &stat = result[idx];
        ++stat.samples;
        sumPower[idx] += record.power;
        if (record.power > stat.maxPower)
            stat.maxPower = record.power;

        if (lastEnergy.contains(record.deviceId)) {
            const double previous = lastEnergy.value(record.deviceId);
            if (record.energy >= previous)
                stat.energy += (record.energy - previous);
        }
        lastEnergy.insert(record.deviceId, record.energy);
    }

    for (int i = 0; i < result.size(); ++i) {
        if (result.at(i).samples > 0)
            result[i].avgPower = sumPower[i] / result.at(i).samples;
    }

    return result;
}
