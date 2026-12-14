#ifndef COMMANDSERVICE_H
#define COMMANDSERVICE_H

#include <QHash>
#include <QJsonObject>
#include <QObject>
#include <QString>

class CommandRepository;
class QTimer;
class TcpServer;

// 命令下发、ACK 匹配与超时处理。
class CommandService : public QObject
{
    Q_OBJECT

public:
    explicit CommandService(TcpServer *server, CommandRepository *repo,
                            QObject *parent = nullptr);

    int pendingCount() const { return m_pending.size(); }

public slots:
    bool sendCommand(const QString &deviceId, const QString &command,
                     const QJsonObject &params = QJsonObject());
    void handleAck(const QString &deviceId, int seq, const QString &result,
                   const QString &error);

signals:
    void commandResult(const QString &deviceId, int seq, const QString &status,
                       const QString &message);
    void logMessage(const QString &text);

private slots:
    void checkTimeouts();

private:
    struct PendingCommand
    {
        QString deviceId;
        QString command;
        qint64 sentMs = 0;
    };

    static QString makeKey(const QString &deviceId, int seq);

    TcpServer *m_server = nullptr;
    CommandRepository *m_repo = nullptr;
    QHash<QString, PendingCommand> m_pending;
    int m_seqCounter = 1000;
    QTimer *m_timer = nullptr;
};

#endif // COMMANDSERVICE_H
