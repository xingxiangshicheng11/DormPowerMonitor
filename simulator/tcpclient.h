#ifndef TCPCLIENT_H
#define TCPCLIENT_H

#include <QJsonObject>
#include <QObject>
#include <QString>

#include "network/framecodec.h"

class QTcpSocket;
class QTimer;

// 模拟器侧 TCP 客户端：连接监控端、收发分帧消息、断线自动重连。
class TcpClient : public QObject
{
    Q_OBJECT

public:
    explicit TcpClient(QObject *parent = nullptr);

    void start(const QString &host, quint16 port);
    void stop();
    bool isConnected() const;
    void sendMessage(const QJsonObject &message);

signals:
    void connected();
    void disconnected();
    void messageReceived(const QJsonObject &message);
    void logMessage(const QString &text);

private slots:
    void onConnected();
    void onDisconnected();
    void onReadyRead();
    void tryReconnect();

private:
    QTcpSocket *m_socket = nullptr;
    QTimer *m_reconnectTimer = nullptr;
    FrameParser m_parser;
    QString m_host;
    quint16 m_port = 0;
    bool m_running = false;
};

#endif // TCPCLIENT_H
