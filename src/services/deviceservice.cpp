#include "deviceservice.h"

#include "common/protocol.h"
#include "database/devicerepository.h"
#include "database/telemetryrepository.h"
#include "network/clientsession.h"

#include <QDateTime>
#include <QSet>
#include <QTimer>

namespace {

QString field(const char *name)
{
    return QString::fromLatin1(name);
}

} // namespace

DeviceService::DeviceService(DeviceModel *model, QObject *parent)
    : QObject(parent)
    , m_model(model)
{
    m_heartbeatTimer = new QTimer(this);
    m_heartbeatTimer->setInterval(3000);
    connect(m_heartbeatTimer, &QTimer::timeout, this, &DeviceService::checkHeartbeats);
    m_heartbeatTimer->start();
}

void DeviceService::setRepositories(DeviceRepository *deviceRepo,
                                    TelemetryRepository *telemetryRepo)
{
    m_deviceRepo = deviceRepo;
    m_telemetryRepo = telemetryRepo;
}

void DeviceService::setOfflineTimeoutMs(int ms)
{
    if (ms >= 1000)
        m_offlineTimeoutMs = ms;
}

void DeviceService::handleMessage(ClientSession *session, const QJsonObject &message)
{
    const QString type = message.value(field(Protocol::Field::MsgType)).toString();
    const QString deviceId = message.value(field(Protocol::Field::DeviceId)).toString();

    if (deviceId.isEmpty()) {
        emit logMessage(QStringLiteral("忽略缺少 device_id 的消息"));
        return;
    }

    if (type == QString::fromLatin1(Protocol::MsgType::Register)) {
        if (session)
            session->addDeviceId(deviceId);

        DeviceInfo info = findDevice(deviceId);
        info.deviceId = deviceId;
        info.room = message.value(field(Protocol::Field::Room)).toString(deviceId);
        info.online = true;
        info.lastSeen = QDateTime::currentDateTime();
        applyDevice(info);
        emit logMessage(QStringLiteral("设备注册：%1（房间 %2）").arg(deviceId, info.room));
        return;
    }

    if (type == QString::fromLatin1(Protocol::MsgType::Telemetry)) {
        if (session)
            session->addDeviceId(deviceId);

        const QJsonObject payload = message.value(field(Protocol::Field::Payload)).toObject();

        DeviceInfo info = findDevice(deviceId);
        info.deviceId = deviceId;
        if (info.room.isEmpty())
            info.room = message.value(field(Protocol::Field::Room)).toString(deviceId);
        info.voltage = payload.value(field(Protocol::Field::Voltage)).toDouble();
        info.current = payload.value(field(Protocol::Field::Current)).toDouble();
        info.power = payload.value(field(Protocol::Field::Power)).toDouble();
        info.energy = payload.value(field(Protocol::Field::Energy)).toDouble();
        info.online = true;
        info.lastSeen = QDateTime::currentDateTime();
        applyDevice(info);

        if (m_telemetryRepo) {
            QString error;
            if (!m_telemetryRepo->insert(info.deviceId, info.room,
                                         info.lastSeen.toMSecsSinceEpoch(),
                                         info.voltage, info.current, info.power, info.energy,
                                         &error)) {
                emit logMessage(QStringLiteral("遥测入库失败：") + error);
            }
        }
        emit telemetryUpdated(info);

        emit logMessage(QStringLiteral("遥测 %1  U=%2V I=%3A P=%4W")
                            .arg(deviceId)
                            .arg(info.voltage, 0, 'f', 1)
                            .arg(info.current, 0, 'f', 2)
                            .arg(info.power, 0, 'f', 1));
        return;
    }

    if (type == QString::fromLatin1(Protocol::MsgType::Heartbeat)) {
        if (session)
            session->addDeviceId(deviceId);

        DeviceInfo info = findDevice(deviceId);
        info.deviceId = deviceId;
        if (info.room.isEmpty())
            info.room = message.value(field(Protocol::Field::Room)).toString(deviceId);
        info.online = true;
        info.lastSeen = QDateTime::currentDateTime();
        applyDevice(info);
        return;
    }

    if (type == QString::fromLatin1(Protocol::MsgType::Ack)) {
        const int seq = message.value(field(Protocol::Field::Seq)).toInt();
        const QJsonObject payload = message.value(field(Protocol::Field::Payload)).toObject();
        const QString result = payload.value(field(Protocol::Field::Result)).toString();
        const QString errorText = payload.value(field(Protocol::Field::Error)).toString();
        emit logMessage(QStringLiteral("ACK %1 seq=%2 result=%3")
                            .arg(deviceId)
                            .arg(seq)
                            .arg(result));
        emit ackReceived(deviceId, seq, result, errorText);
        return;
    }

    if (type == QString::fromLatin1(Protocol::MsgType::Event)) {
        emit logMessage(QStringLiteral("设备事件：%1").arg(deviceId));
    }
}

void DeviceService::handleSessionClosed(ClientSession *session)
{
    if (!session)
        return;

    const QSet<QString> deviceIds = session->deviceIds();
    for (const QString &deviceId : deviceIds) {
        DeviceInfo info = findDevice(deviceId);
        if (info.online) {
            info.online = false;
            applyDevice(info);
            emit logMessage(QStringLiteral("设备断开：%1").arg(deviceId));
        }
    }
}

void DeviceService::checkHeartbeats()
{
    const QDateTime now = QDateTime::currentDateTime();
    const QVector<DeviceInfo> all = m_model->devices();

    for (const DeviceInfo &device : all) {
        if (!device.online || !device.lastSeen.isValid())
            continue;
        const qint64 elapsedMs = device.lastSeen.msecsTo(now);
        if (elapsedMs <= m_offlineTimeoutMs)
            continue;

        DeviceInfo updated = device;
        updated.online = false;
        applyDevice(updated);
        emit logMessage(QStringLiteral("心跳超时，设备离线：%1").arg(device.deviceId));
    }
}

DeviceInfo DeviceService::findDevice(const QString &deviceId) const
{
    const QVector<DeviceInfo> all = m_model->devices();
    for (const DeviceInfo &device : all) {
        if (device.deviceId == deviceId)
            return device;
    }
    DeviceInfo empty;
    empty.deviceId = deviceId;
    return empty;
}

void DeviceService::applyDevice(const DeviceInfo &info)
{
    m_model->upsertDevice(info);

    if (m_deviceRepo) {
        QString error;
        if (!m_deviceRepo->upsertDevice(info, &error))
            emit logMessage(QStringLiteral("设备入库失败：") + error);
    }

    int online = 0;
    double totalEnergy = 0.0;
    const QVector<DeviceInfo> all = m_model->devices();
    for (const DeviceInfo &device : all) {
        if (device.online)
            ++online;
        totalEnergy += device.energy;
    }
    emit statsChanged(online, all.size(), totalEnergy);
}
