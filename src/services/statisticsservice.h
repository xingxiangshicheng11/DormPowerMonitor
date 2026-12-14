#ifndef STATISTICSSERVICE_H
#define STATISTICSSERVICE_H

#include <QDateTime>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QVector>

class TelemetryRepository;

// 单个时段的用电统计结果
struct TimeOfUseStat
{
    QString period;      // 峰 / 平 / 谷
    int samples = 0;     // 采样数
    double avgPower = 0.0; // 平均功率 (W)
    double maxPower = 0.0; // 最大功率 (W)
    double energy = 0.0;   // 估算用电量 (kWh)，按设备相邻样本电量差累计
};

// 用电统计：峰/平/谷分时统计。
class StatisticsService : public QObject
{
    Q_OBJECT

public:
    explicit StatisticsService(TelemetryRepository *repo, QObject *parent = nullptr);

    QVector<TimeOfUseStat> timeOfUseStats(const QDateTime &start, const QDateTime &end,
                                          QString *error = nullptr) const;

    static QString periodForHour(int hour);
    static QStringList periodOrder();

private:
    TelemetryRepository *m_repo = nullptr;
};

#endif // STATISTICSSERVICE_H
