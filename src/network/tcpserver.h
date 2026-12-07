#ifndef TCPSERVER_H
#define TCPSERVER_H

#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QString>

class ClientSession;
class QTcpServer;

// TCP 服务端：监听端口、接受多个设备连接、转发消息与日志信号。
class TcpServer : public QObject
{
    Q_OBJECT

public:
    explicit TcpServer(QObject *parent = nullptr);

    bool start(quint16 port);
    void stop();
    bool isListening() const;
    quint16 port() const;

    QList<ClientSession *> sessions() const { return m_sessions; }

signals:
    void listening(quint16 port);
    void listenFailed(const QString &error);
    void sessionOpened(ClientSession *session);
    void sessionClosed(ClientSession *session);
    void messageReceived(ClientSession *session, const QJsonObject &message);
    void framesDropped(ClientSession *session, quint32 totalDropped);
    void logMessage(const QString &text);

private slots:
    void onNewConnection();
    void onSessionDisconnected(ClientSession *session);

private:
    QTcpServer *m_server = nullptr;
    QList<ClientSession *> m_sessions;
};

#endif // TCPSERVER_H
