#include "tcpserver.h"

#include "network/clientsession.h"

#include <QHostAddress>
#include <QTcpServer>
#include <QTcpSocket>

TcpServer::TcpServer(QObject *parent)
    : QObject(parent)
    , m_server(new QTcpServer(this))
{
    connect(m_server, &QTcpServer::newConnection, this, &TcpServer::onNewConnection);
}

bool TcpServer::start(quint16 port)
{
    stop();

    if (!m_server->listen(QHostAddress::Any, port)) {
        const QString error = m_server->errorString();
        emit logMessage(QStringLiteral("监听失败：") + error);
        emit listenFailed(error);
        return false;
    }

    emit logMessage(QStringLiteral("开始监听端口 %1").arg(m_server->serverPort()));
    emit listening(m_server->serverPort());
    return true;
}

void TcpServer::stop()
{
    if (m_server->isListening()) {
        m_server->close();
        emit logMessage(QStringLiteral("已停止监听"));
    }
}

bool TcpServer::isListening() const
{
    return m_server->isListening();
}

quint16 TcpServer::port() const
{
    return m_server->serverPort();
}

void TcpServer::onNewConnection()
{
    while (m_server->hasPendingConnections()) {
        QTcpSocket *socket = m_server->nextPendingConnection();
        auto *session = new ClientSession(socket, this);

        connect(session, &ClientSession::messageReceived,
                this, &TcpServer::messageReceived);
        connect(session, &ClientSession::framesDropped,
                this, &TcpServer::framesDropped);
        connect(session, &ClientSession::disconnected,
                this, &TcpServer::onSessionDisconnected);

        m_sessions.append(session);
        emit sessionOpened(session);
        emit logMessage(QStringLiteral("设备连接：%1:%2")
                            .arg(session->peerAddress())
                            .arg(session->peerPort()));
    }
}

void TcpServer::onSessionDisconnected(ClientSession *session)
{
    if (m_sessions.removeAll(session) > 0) {
        emit logMessage(QStringLiteral("设备断开：%1").arg(session->displayName()));
        emit sessionClosed(session);
    }
    session->deleteLater();
}
