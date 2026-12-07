#include "clientsession.h"

#include "network/framecodec.h"

#include <QAbstractSocket>
#include <QHostAddress>
#include <QTcpSocket>

ClientSession::ClientSession(QTcpSocket *socket, QObject *parent)
    : QObject(parent)
    , m_socket(socket)
{
    m_socket->setParent(this);
    m_peerAddress = m_socket->peerAddress().toString();
    m_peerPort = m_socket->peerPort();
    m_lastSeen = QDateTime::currentDateTime();

    connect(m_socket, &QTcpSocket::readyRead, this, &ClientSession::onReadyRead);
    connect(m_socket, &QTcpSocket::disconnected, this, &ClientSession::onDisconnected);
}

void ClientSession::sendMessage(const QJsonObject &message)
{
    if (m_socket && m_socket->state() == QAbstractSocket::ConnectedState)
        m_socket->write(FrameCodec::encode(message));
}

void ClientSession::onReadyRead()
{
    const QByteArray data = m_socket->readAll();
    if (data.isEmpty())
        return;

    const quint32 droppedBefore = m_parser.droppedFrames();
    const QList<QJsonObject> frames = m_parser.append(data);

    for (const QJsonObject &message : frames) {
        touch();
        emit messageReceived(this, message);
    }

    if (m_parser.droppedFrames() != droppedBefore)
        emit framesDropped(this, m_parser.droppedFrames());
}

void ClientSession::onDisconnected()
{
    emit disconnected(this);
}
