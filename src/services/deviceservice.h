#ifndef DEVICESERVICE_H
#define DEVICESERVICE_H

#include <QJsonObject>
#include <QObject>
#include <QString>

#include "models/devicemodel.h"

class ClientSession;
class QTimer;

// 处理来自设备的协议消息，更新 DeviceModel，判断在线/离线并记录日志。
class DeviceService : public QObject
{
    Q_OBJECT

public:
    explicit DeviceService(DeviceModel *model, QObject *parent = nullptr);

    void handleMessage(ClientSession *session, const QJsonObject &message);
    void handleSessionClosed(ClientSession *session);

signals:
    void statsChanged(int online, int total);
    void logMessage(const QString &text);

private slots:
    void checkHeartbeats();

private:
    DeviceInfo findDevice(const QString &deviceId) const;
    void applyDevice(const DeviceInfo &info);

    DeviceModel *m_model = nullptr;
    QTimer *m_heartbeatTimer = nullptr;
};

#endif // DEVICESERVICE_H
