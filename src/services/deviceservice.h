#ifndef DEVICESERVICE_H
#define DEVICESERVICE_H

#include <QJsonObject>
#include <QObject>
#include <QString>

#include "models/devicemodel.h"

class ClientSession;
class DeviceRepository;
class TelemetryRepository;
class QTimer;

// 处理来自设备的协议消息，更新 DeviceModel，判断在线/离线并持久化设备与遥测。
class DeviceService : public QObject
{
    Q_OBJECT

public:
    explicit DeviceService(DeviceModel *model, QObject *parent = nullptr);

    void setRepositories(DeviceRepository *deviceRepo, TelemetryRepository *telemetryRepo);

    void setOfflineTimeoutMs(int ms);
    int offlineTimeoutMs() const { return m_offlineTimeoutMs; }

    void handleMessage(ClientSession *session, const QJsonObject &message);
    void handleSessionClosed(ClientSession *session);

signals:
    void statsChanged(int online, int total, double totalEnergy);
    void telemetryUpdated(const DeviceInfo &info);
    void ackReceived(const QString &deviceId, int seq, const QString &result,
                     const QString &error);
    void logMessage(const QString &text);

private slots:
    void checkHeartbeats();

private:
    DeviceInfo findDevice(const QString &deviceId) const;
    void applyDevice(const DeviceInfo &info);

    DeviceModel *m_model = nullptr;
    QTimer *m_heartbeatTimer = nullptr;
    DeviceRepository *m_deviceRepo = nullptr;
    TelemetryRepository *m_telemetryRepo = nullptr;
    int m_offlineTimeoutMs = 15000;
};

#endif // DEVICESERVICE_H
