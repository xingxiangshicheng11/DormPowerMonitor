#include "tcpclient.h"

#include <QAbstractSocket>
#include <QTcpSocket>
#include <QTimer>

TcpClient::TcpClient(QObject *parent)
    : QObject(parent)
    , m_socket(new QTcpSocket(this))
    , m_reconnectTimer(new QTimer(this))
{
    m_reconnectTimer->setInterval(3000);
    m_reconnectTimer->setSingleShot(true);

    connect(m_reconnectTimer, &QTimer::timeout, this, &TcpClient::tryReconnect);
    connect(m_socket, &QTcpSocket::connected, this, &TcpClient::onConnected);
    connect(m_socket, &QTcpSocket::disconnected, this, &TcpClient::onDisconnected);
    connect(m_socket, &QTcpSocket::readyRead, this, &TcpClient::onReadyRead);
    connect(m_socket,
            QOverload<QAbstractSocket::SocketError>::of(&QTcpSocket::error),
            this, [this](QAbstractSocket::SocketError) {
                emit logMessage(QStringLiteral("Socket 错误：") + m_socket->errorString());
                if (m_running && !isConnected())
                    m_reconnectTimer->start();
            });
}

void TcpClient::start(const QString &host, quint16 port)
{
    m_host = host;
    m_port = port;
    m_running = true;
    m_parser.reset();

    if (m_socket->state() == QAbstractSocket::UnconnectedState)
        m_socket->connectToHost(m_host, m_port);
}

void TcpClient::stop()
{
    m_running = false;
    m_reconnectTimer->stop();
    if (m_socket->state() != QAbstractSocket::UnconnectedState)
        m_socket->disconnectFromHost();
    m_socket->abort();
}

bool TcpClient::isConnected() const
{
    return m_socket->state() == QAbstractSocket::ConnectedState;
}

void TcpClient::sendMessage(const QJsonObject &message)
{
    if (isConnected())
        m_socket->write(FrameCodec::encode(message));
}

void TcpClient::onConnected()
{
    emit logMessage(QStringLiteral("已连接服务器 %1:%2").arg(m_host).arg(m_port));
    emit connected();
}

void TcpClient::onDisconnected()
{
    emit logMessage(QStringLiteral("与服务器断开"));
    emit disconnected();
    if (m_running)
        m_reconnectTimer->start();
}

void TcpClient::onReadyRead()
{
    const QList<QJsonObject> frames = m_parser.append(m_socket->readAll());
    for (const QJsonObject &message : frames)
        emit messageReceived(message);
}

void TcpClient::tryReconnect()
{
    if (!m_running || isConnected())
        return;
    emit logMessage(QStringLiteral("尝试重连 %1:%2 …").arg(m_host).arg(m_port));
    m_socket->abort();
    m_socket->connectToHost(m_host, m_port);
}
