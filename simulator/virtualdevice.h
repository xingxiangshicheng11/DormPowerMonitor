#ifndef VIRTUALDEVICE_H
#define VIRTUALDEVICE_H

#include <QJsonObject>
#include <QString>

// 单个虚拟用电设备：自身维护用电状态并生成结构化遥测消息。
// 数据经 TCP 发送，而不是在界面里直接随机刷新。
class VirtualDevice
{
public:
    VirtualDevice() = default;
    VirtualDevice(const QString &deviceId, const QString &room, double baseCurrent);

    QString deviceId() const { return m_deviceId; }
    QString room() const { return m_room; }

    bool isOnline() const { return m_online; }
    void setOnline(bool online) { m_online = online; }

    void step(double seconds);

    double voltage() const { return m_voltage; }
    double current() const { return m_current; }
    double power() const { return m_power; }
    double energy() const { return m_energy; }

    QJsonObject registerMessage();
    QJsonObject telemetryMessage();
    QJsonObject heartbeatMessage();

private:
    QJsonObject makeMessage(const char *msgType, const QJsonObject &payload);

    QString m_deviceId;
    QString m_room;
    bool m_online = true;
    double m_baseCurrent = 0.5;
    double m_voltage = 220.0;
    double m_current = 0.0;
    double m_power = 0.0;
    double m_energy = 0.0;
    quint64 m_seq = 0;
};

#endif // VIRTUALDEVICE_H
