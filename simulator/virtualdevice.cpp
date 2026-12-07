#include "virtualdevice.h"

#include "common/protocol.h"

#include <QDateTime>
#include <QRandomGenerator>

VirtualDevice::VirtualDevice(const QString &deviceId, const QString &room, double baseCurrent)
    : m_deviceId(deviceId)
    , m_room(room)
    , m_baseCurrent(baseCurrent)
{
}

void VirtualDevice::step(double seconds)
{
    QRandomGenerator *rng = QRandomGenerator::global();

    m_voltage = 220.0 + (rng->generateDouble() - 0.5) * 6.0; // 217~223V

    double factor = 0.85 + rng->generateDouble() * 0.35;
    double current = m_baseCurrent * factor;

    // 偶发超载，用于后续阈值告警测试
    if (rng->generateDouble() < 0.05)
        current *= 5.0;

    m_current = current;
    m_power = m_voltage * m_current;

    if (seconds > 0.0)
        m_energy += m_power * seconds / 3600.0 / 1000.0; // kWh
}

QJsonObject VirtualDevice::makeMessage(const char *msgType, const QJsonObject &payload)
{
    QJsonObject message;
    message[QString::fromLatin1(Protocol::Field::DeviceId)] = m_deviceId;
    message[QString::fromLatin1(Protocol::Field::Room)] = m_room;
    message[QString::fromLatin1(Protocol::Field::MsgType)] = QString::fromLatin1(msgType);
    message[QString::fromLatin1(Protocol::Field::Timestamp)] =
        static_cast<double>(QDateTime::currentMSecsSinceEpoch());
    message[QString::fromLatin1(Protocol::Field::Seq)] =
        static_cast<double>(++m_seq);
    message[QString::fromLatin1(Protocol::Field::Payload)] = payload;
    return message;
}

QJsonObject VirtualDevice::registerMessage()
{
    QJsonObject payload;
    payload[QString::fromLatin1(Protocol::Field::Type)] = QStringLiteral("meter");
    return makeMessage(Protocol::MsgType::Register, payload);
}

QJsonObject VirtualDevice::telemetryMessage()
{
    QJsonObject payload;
    payload[QString::fromLatin1(Protocol::Field::Voltage)] = m_voltage;
    payload[QString::fromLatin1(Protocol::Field::Current)] = m_current;
    payload[QString::fromLatin1(Protocol::Field::Power)] = m_power;
    payload[QString::fromLatin1(Protocol::Field::Energy)] = m_energy;
    return makeMessage(Protocol::MsgType::Telemetry, payload);
}

QJsonObject VirtualDevice::heartbeatMessage()
{
    QJsonObject payload;
    payload[QString::fromLatin1(Protocol::Field::Status)] =
        m_online ? QStringLiteral("online") : QStringLiteral("offline");
    return makeMessage(Protocol::MsgType::Heartbeat, payload);
}
