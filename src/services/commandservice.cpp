#include "commandservice.h"

#include "common/protocol.h"
#include "database/commandrepository.h"
#include "network/clientsession.h"
#include "network/tcpserver.h"

#include <QDateTime>
#include <QJsonDocument>
#include <QList>
#include <QTimer>

namespace {
const qint64 kCommandTimeoutMs = 5000; // 命令应答超时时间
}

CommandService::CommandService(TcpServer *server, CommandRepository *repo, QObject *parent)
    : QObject(parent)
    , m_server(server)
    , m_repo(repo)
{
    m_timer = new QTimer(this);
    m_timer->setInterval(500);
    connect(m_timer, &QTimer::timeout, this, &CommandService::checkTimeouts);
    m_timer->start();
}

QString CommandService::makeKey(const QString &deviceId, int seq)
{
    return deviceId + QLatin1Char('#') + QString::number(seq);
}

bool CommandService::sendCommand(const QString &deviceId, const QString &command,
                                 const QJsonObject &params)
{
    if (!m_server)
        return false;

    ClientSession *target = nullptr;
    const QList<ClientSession *> sessions = m_server->sessions();
    for (ClientSession *session : sessions) {
        if (session->deviceId() == deviceId || session->deviceIds().contains(deviceId)) {
            target = session;
            break;
        }
    }

    if (!target) {
        emit logMessage(QStringLiteral("设备未连接，无法下发命令：") + deviceId);
        emit commandResult(deviceId, -1, QStringLiteral("failed"),
                           QStringLiteral("设备未连接"));
        return false;
    }

    const int seq = ++m_seqCounter;
    const qint64 now = QDateTime::currentMSecsSinceEpoch();

    QJsonObject message;
    message[QString::fromLatin1(Protocol::Field::DeviceId)] = deviceId;
    message[QString::fromLatin1(Protocol::Field::MsgType)] =
        QString::fromLatin1(Protocol::MsgType::Command);
    message[QString::fromLatin1(Protocol::Field::Command)] = command;
    message[QString::fromLatin1(Protocol::Field::Params)] = params;
    message[QString::fromLatin1(Protocol::Field::Seq)] = seq;
    message[QString::fromLatin1(Protocol::Field::Timestamp)] = static_cast<double>(now);
    target->sendMessage(message);

    if (m_repo) {
        const QString paramsJson = QString::fromUtf8(
            QJsonDocument(params).toJson(QJsonDocument::Compact));
        QString error;
        if (!m_repo->insert(deviceId, command, paramsJson, seq,
                            QStringLiteral("sent"), now, &error)) {
            emit logMessage(QStringLiteral("命令入库失败：") + error);
        }
    }

    PendingCommand pending;
    pending.deviceId = deviceId;
    pending.command = command;
    pending.sentMs = now;
    m_pending.insert(makeKey(deviceId, seq), pending);

    emit logMessage(QStringLiteral("下发命令：%1 → %2 (seq=%3)")
                        .arg(deviceId, command).arg(seq));
    emit commandResult(deviceId, seq, QStringLiteral("sent"),
                       QStringLiteral("已发送，等待应答"));
    return true;
}

void CommandService::handleAck(const QString &deviceId, int seq,
                               const QString &result, const QString &error)
{
    const QString key = makeKey(deviceId, seq);
    if (!m_pending.contains(key)) {
        emit logMessage(QStringLiteral("收到未匹配的 ACK：%1 seq=%2").arg(deviceId).arg(seq));
        return;
    }

    const PendingCommand pending = m_pending.take(key);
    const bool ok = (result == QStringLiteral("ok"));
    const QString status = ok ? QStringLiteral("ack") : QStringLiteral("failed");
    const qint64 now = QDateTime::currentMSecsSinceEpoch();

    if (m_repo) {
        QString dbError;
        if (!m_repo->updateAck(deviceId, seq, status, result, error, now, &dbError))
            emit logMessage(QStringLiteral("ACK 入库失败：") + dbError);
    }

    emit logMessage(QStringLiteral("命令应答：%1 %2 seq=%3 → %4")
                        .arg(deviceId, pending.command).arg(seq).arg(result));
    emit commandResult(deviceId, seq, status,
                       ok ? QStringLiteral("成功") : (QStringLiteral("失败：") + error));
}

void CommandService::checkTimeouts()
{
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    QList<QString> expired;
    for (auto it = m_pending.constBegin(); it != m_pending.constEnd(); ++it) {
        if (now - it.value().sentMs > kCommandTimeoutMs)
            expired.append(it.key());
    }

    for (const QString &key : expired) {
        const PendingCommand pending = m_pending.take(key);
        const int seq = key.section(QLatin1Char('#'), 1).toInt();
        if (m_repo) {
            QString dbError;
            m_repo->updateAck(pending.deviceId, seq, QStringLiteral("timeout"),
                              QString(), QStringLiteral("命令超时"), now, &dbError);
        }
        emit logMessage(QStringLiteral("命令超时：%1 %2 seq=%3")
                            .arg(pending.deviceId, pending.command).arg(seq));
        emit commandResult(pending.deviceId, seq, QStringLiteral("timeout"),
                           QStringLiteral("命令超时"));
    }
}
