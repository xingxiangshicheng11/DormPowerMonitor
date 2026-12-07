#ifndef CLIENTSESSION_H
#define CLIENTSESSION_H

#include <QDateTime>
#include <QJsonObject>
#include <QObject>
#include <QSet>
#include <QString>

#include "network/framecodec.h"

class QTcpSocket;

// 维护单个设备 TCP 连接：接收缓冲、分帧解析、设备标识、最近活跃时间、发送。
class ClientSession : public QObject
{
    Q_OBJECT

public:
    explicit ClientSession(QTcpSocket *socket, QObject *parent = nullptr);

    QString deviceId() const { return m_deviceId; }
    void setDeviceId(const QString &id) { m_deviceId = id; }

    // 单个连接可能承载多个设备（网关式模拟器），记录其上报过的所有设备ID
    void addDeviceId(const QString &id)
    {
        m_deviceIds.insert(id);
        m_deviceId = id;
    }
    QSet<QString> deviceIds() const { return m_deviceIds; }

    QDateTime lastSeen() const { return m_lastSeen; }
    void touch() { m_lastSeen = QDateTime::currentDateTime(); }

    void sendMessage(const QJsonObject &message);

    QString peerAddress() const { return m_peerAddress; }
    quint16 peerPort() const { return m_peerPort; }
    QString displayName() const
    {
        return m_deviceId.isEmpty() ? m_peerAddress : m_deviceId;
    }

signals:
    void messageReceived(ClientSession *session, const QJsonObject &message);
    void framesDropped(ClientSession *session, quint32 totalDropped);
    void disconnected(ClientSession *session);

private slots:
    void onReadyRead();
    void onDisconnected();

private:
    QTcpSocket *m_socket = nullptr;
    FrameParser m_parser;
    QString m_deviceId;
    QSet<QString> m_deviceIds;
    QDateTime m_lastSeen;
    QString m_peerAddress;
    quint16 m_peerPort = 0;
};

#endif // CLIENTSESSION_H
