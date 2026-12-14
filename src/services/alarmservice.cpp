#include "alarmservice.h"

#include <QDateTime>

namespace {
const qint64 kAlarmCooldownMs = 30000; // 同一设备同一类型告警冷却时间
}

AlarmService::AlarmService(AlarmRepository *repo, QObject *parent)
    : QObject(parent)
    , m_repo(repo)
{
}

void AlarmService::setThresholds(double powerLimitW, double currentLimitA)
{
    if (powerLimitW > 0.0)
        m_powerLimit = powerLimitW;
    if (currentLimitA > 0.0)
        m_currentLimit = currentLimitA;
}

QVector<AlarmRecord> AlarmService::alarms() const
{
    return m_repo ? m_repo->queryAll() : QVector<AlarmRecord>();
}

int AlarmService::unconfirmedCount() const
{
    return m_repo ? m_repo->unconfirmedCount() : 0;
}

void AlarmService::checkTelemetry(const DeviceInfo &info)
{
    raiseIfNeeded(info, info.power > m_powerLimit, QStringLiteral("OVERPOWER"),
                  QStringLiteral("严重"), QStringLiteral("功率超过阈值"),
                  info.power, m_powerLimit);
    raiseIfNeeded(info, info.current > m_currentLimit, QStringLiteral("OVERCURRENT"),
                  QStringLiteral("警告"), QStringLiteral("电流超过阈值"),
                  info.current, m_currentLimit);
}

void AlarmService::raiseIfNeeded(const DeviceInfo &info, bool condition,
                                 const QString &code, const QString &level,
                                 const QString &message, double value, double threshold)
{
    if (!condition)
        return;

    const QString key = info.deviceId + QLatin1Char('/') + code;
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    if (m_lastRaised.contains(key) && now - m_lastRaised.value(key) < kAlarmCooldownMs)
        return;

    AlarmRecord alarm;
    alarm.deviceId = info.deviceId;
    alarm.room = info.room;
    alarm.level = level;
    alarm.code = code;
    alarm.message = message;
    alarm.value = value;
    alarm.threshold = threshold;
    alarm.ts = now;

    if (m_repo) {
        QString error;
        if (!m_repo->insert(alarm, &error)) {
            emit logMessage(QStringLiteral("告警入库失败：") + error);
            return;
        }
    }

    m_lastRaised.insert(key, now);
    emit logMessage(QStringLiteral("产生告警：[%1] %2 %3=%4（阈值 %5）")
                        .arg(level, info.deviceId, code)
                        .arg(value, 0, 'f', 2)
                        .arg(threshold, 0, 'f', 2));
    emit alarmRaised(alarm);
    emit alarmCountChanged(unconfirmedCount());
}

bool AlarmService::confirmAlarm(int id, const QString &note)
{
    if (!m_repo)
        return false;
    QString error;
    if (!m_repo->confirm(id, note, &error)) {
        emit logMessage(QStringLiteral("确认告警失败：") + error);
        return false;
    }
    emit logMessage(QStringLiteral("告警 #%1 已确认").arg(id));
    emit alarmsChanged();
    emit alarmCountChanged(unconfirmedCount());
    return true;
}

bool AlarmService::updateNote(int id, const QString &note)
{
    if (!m_repo)
        return false;
    QString error;
    if (!m_repo->updateNote(id, note, &error)) {
        emit logMessage(QStringLiteral("更新备注失败：") + error);
        return false;
    }
    emit logMessage(QStringLiteral("告警 #%1 备注已更新").arg(id));
    emit alarmsChanged();
    return true;
}

bool AlarmService::closeAlarm(int id)
{
    if (!m_repo)
        return false;
    QString error;
    if (!m_repo->close(id, &error)) {
        emit logMessage(QStringLiteral("关闭告警失败：") + error);
        return false;
    }
    emit logMessage(QStringLiteral("告警 #%1 已关闭").arg(id));
    emit alarmsChanged();
    emit alarmCountChanged(unconfirmedCount());
    return true;
}
