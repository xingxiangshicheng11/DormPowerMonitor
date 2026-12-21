#ifndef ALARMSERVICE_H
#define ALARMSERVICE_H

#include <QHash>
#include <QObject>
#include <QString>
#include <QVector>

#include "database/alarmrepository.h"
#include "models/devicemodel.h"

// 阈值告警：根据遥测数据判断超限并入库，提供确认/备注/关闭。
class AlarmService : public QObject
{
    Q_OBJECT

public:
    explicit AlarmService(AlarmRepository *repo, QObject *parent = nullptr);

    void setThresholds(double powerLimitW, double currentLimitA);
    double powerLimit() const { return m_powerLimit; }
    double currentLimit() const { return m_currentLimit; }

    QVector<AlarmRecord> alarms() const;
    int unconfirmedCount() const;

public slots:
    void checkTelemetry(const DeviceInfo &info);
    bool confirmAlarm(int id, const QString &note);
    bool updateNote(int id, const QString &note);
    bool closeAlarm(int id);

signals:
    void alarmRaised(const AlarmRecord &alarm);
    void alarmsChanged();
    void alarmCountChanged(int unconfirmed);
    void logMessage(const QString &text);

private:
    void raiseIfNeeded(const DeviceInfo &info, bool condition, const QString &code,
                       const QString &level, const QString &message,
                       double value, double threshold);

    AlarmRepository *m_repo = nullptr;
    double m_powerLimit = 1000.0;  // W
    double m_currentLimit = 5.0;   // A
    QHash<QString, qint64> m_lastRaised;
    QHash<QString, double> m_lastPower;      // 每设备上一次功率，用于夜间突增判断
    QHash<QString, int> m_highPowerStreak;   // 每设备夜间连续高功率计数
};

#endif // ALARMSERVICE_H
