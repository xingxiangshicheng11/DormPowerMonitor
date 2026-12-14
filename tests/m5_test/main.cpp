#include "common/protocol.h"
#include "database/commandrepository.h"
#include "database/databasemanager.h"
#include "database/telemetryrepository.h"
#include "export/exportservice.h"
#include "models/devicemodel.h"
#include "network/clientsession.h"
#include "network/framecodec.h"
#include "network/tcpserver.h"
#include "services/commandservice.h"
#include "services/deviceservice.h"

#include <QAbstractSocket>
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSqlQuery>
#include <QTcpSocket>
#include <QThread>
#include <QVariant>

#include <cmath>
#include <cstdio>
#include <functional>

namespace {

int g_failures = 0;

void check(bool condition, const char *name)
{
    if (condition) {
        std::printf("PASS  %s\n", name);
    } else {
        std::printf("FAIL  %s\n", name);
        ++g_failures;
    }
}

bool waitUntil(const std::function<bool()> &predicate, int timeoutMs)
{
    QElapsedTimer timer;
    timer.start();
    while (!predicate() && timer.elapsed() < timeoutMs) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
        QThread::msleep(5);
    }
    return predicate();
}

QString field(const char *name)
{
    return QString::fromLatin1(name);
}

QString queryCommandStatus(DatabaseManager &db, int seq)
{
    QSqlQuery query(db.database());
    query.prepare(QStringLiteral("SELECT status FROM commands WHERE seq = ?"));
    query.addBindValue(seq);
    if (query.exec() && query.next())
        return query.value(0).toString();
    return QString();
}

} // namespace

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    // ---------- 导出测试 ----------
    {
        TelemetryRecord r1;
        r1.deviceId = QStringLiteral("A101");
        r1.room = QStringLiteral("A101");
        r1.ts = 1700000000000LL;
        r1.voltage = 220.5;
        r1.current = 1.25;
        r1.power = 275.6;
        r1.energy = 12.8;

        TelemetryRecord r2 = r1;
        r2.deviceId = QStringLiteral("A102");
        r2.room = QStringLiteral("A102");
        r2.ts += 2000;
        r2.power = 440.0;

        const QVector<TelemetryRecord> records = {r1, r2};
        const QString csvPath = QDir::tempPath() + QStringLiteral("/dorm_export_test.csv");
        const QString jsonPath = QDir::tempPath() + QStringLiteral("/dorm_export_test.json");
        QFile::remove(csvPath);
        QFile::remove(jsonPath);

        QString error;
        check(ExportService::exportCsv(csvPath, records, &error), "csv export success");
        QFile csvFile(csvPath);
        if (csvFile.open(QIODevice::ReadOnly)) {
            const QByteArray content = csvFile.readAll();
            check(content.contains("设备ID") && content.contains("A101")
                      && content.contains("275.60") && content.contains("A102"),
                  "csv content correct");
            check(content.count('\n') == 3, "csv row count");
            csvFile.close();
        }

        check(ExportService::exportJson(jsonPath, records, &error), "json export success");
        QFile jsonFile(jsonPath);
        if (jsonFile.open(QIODevice::ReadOnly)) {
            const QJsonDocument doc = QJsonDocument::fromJson(jsonFile.readAll());
            check(doc.isArray() && doc.array().size() == 2
                      && doc.array().first().toObject()
                                 .value(QStringLiteral("device_id")).toString()
                             == QStringLiteral("A101"),
                  "json content correct");
            jsonFile.close();
        }
        QFile::remove(csvPath);
        QFile::remove(jsonPath);
    }

    // ---------- 数据库：排行 + 命令 ACK/超时 ----------
    const QString dbPath = QDir::tempPath() + QStringLiteral("/dorm_m5_test.db");
    QFile::remove(dbPath);

    DatabaseManager db;
    QString error;
    check(db.open(dbPath, &error), "open database");

    CommandRepository commandRepo(&db);
    TelemetryRepository telemetryRepo(&db);

    // 房间排行
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    telemetryRepo.insert(QStringLiteral("A101"), QStringLiteral("A101"), now + 1, 220.0, 1.0, 220.0, 0.1);
    telemetryRepo.insert(QStringLiteral("A101"), QStringLiteral("A101"), now + 2, 220.0, 1.0, 220.0, 0.2);
    telemetryRepo.insert(QStringLiteral("A102"), QStringLiteral("A102"), now + 3, 220.0, 2.0, 440.0, 0.3);
    const QVector<RoomRankRecord> ranking =
        telemetryRepo.roomRanking(now - 1000, now + 100000, 5, &error);
    check(ranking.size() == 2 && ranking.first().room == QStringLiteral("A102")
              && std::fabs(ranking.first().avgPower - 440.0) < 0.01,
          "room ranking by avg power");

    // 命令 ACK 闭环
    DeviceModel model;
    DeviceService deviceService(&model);
    TcpServer server;
    CommandService commandService(&server, &commandRepo);

    QObject::connect(&server, &TcpServer::messageReceived,
                     &deviceService, &DeviceService::handleMessage);
    QObject::connect(&server, &TcpServer::sessionClosed,
                     &deviceService, &DeviceService::handleSessionClosed);
    QObject::connect(&deviceService, &DeviceService::ackReceived,
                     &commandService, &CommandService::handleAck);

    check(server.start(0), "server started");
    QTcpSocket client;
    client.connectToHost(QStringLiteral("127.0.0.1"), server.port());
    check(waitUntil([&] { return client.state() == QAbstractSocket::ConnectedState; }, 3000),
          "simulator client connected");

    // 注册 A101，使会话关联该设备
    {
        QJsonObject payload;
        payload[field(Protocol::Field::Type)] = QStringLiteral("meter");
        QJsonObject reg;
        reg[field(Protocol::Field::DeviceId)] = QStringLiteral("A101");
        reg[field(Protocol::Field::Room)] = QStringLiteral("A101");
        reg[field(Protocol::Field::MsgType)] = QString::fromLatin1(Protocol::MsgType::Register);
        reg[field(Protocol::Field::Timestamp)] = static_cast<double>(now);
        reg[field(Protocol::Field::Seq)] = 1;
        reg[field(Protocol::Field::Payload)] = payload;
        client.write(FrameCodec::encode(reg));
        client.flush();
    }
    check(waitUntil([&] { return model.rowCount() == 1; }, 3000), "device registered");

    // 下发命令并读取模拟器侧收到的命令
    check(commandService.sendCommand(QStringLiteral("A101"), QStringLiteral("reset"), QJsonObject()),
          "send command");

    FrameParser clientParser;
    QList<QJsonObject> received;
    waitUntil([&] {
        if (client.bytesAvailable() > 0) {
            const QList<QJsonObject> frames = clientParser.append(client.readAll());
            for (const QJsonObject &frame : frames)
                received.append(frame);
        }
        return !received.isEmpty();
    }, 3000);
    check(!received.isEmpty()
              && received.first().value(field(Protocol::Field::MsgType)).toString()
                     == QString::fromLatin1(Protocol::MsgType::Command)
              && received.first().value(field(Protocol::Field::Command)).toString()
                     == QStringLiteral("reset"),
          "simulator received command");

    const int seq = received.isEmpty() ? -1 : received.first().value(field(Protocol::Field::Seq)).toInt();

    // 模拟器返回 ACK
    {
        QJsonObject payload;
        payload[field(Protocol::Field::Result)] = QStringLiteral("ok");
        payload[field(Protocol::Field::Error)] = QString();
        QJsonObject ack;
        ack[field(Protocol::Field::DeviceId)] = QStringLiteral("A101");
        ack[field(Protocol::Field::MsgType)] = QString::fromLatin1(Protocol::MsgType::Ack);
        ack[field(Protocol::Field::Timestamp)] = static_cast<double>(now);
        ack[field(Protocol::Field::Seq)] = seq;
        ack[field(Protocol::Field::Payload)] = payload;
        client.write(FrameCodec::encode(ack));
        client.flush();
    }
    check(waitUntil([&] { return commandService.pendingCount() == 0; }, 3000),
          "ack matched command");
    check(queryCommandStatus(db, seq) == QStringLiteral("ack"), "ack status persisted");

    // 超时测试：下发后不应答
    check(commandService.sendCommand(QStringLiteral("A101"), QStringLiteral("set_limit"), QJsonObject()),
          "send command for timeout");
    check(waitUntil([&] { return commandService.pendingCount() == 1; }, 1000), "command pending");
    check(waitUntil([&] { return commandService.pendingCount() == 0; }, 8000),
          "command timeout detected");
    check(queryCommandStatus(db, seq + 1) == QStringLiteral("timeout"), "timeout status persisted");

    client.disconnectFromHost();
    server.stop();
    db.close();
    QFile::remove(dbPath);

    if (g_failures == 0)
        std::printf("ALL M5 TESTS PASSED\n");
    else
        std::printf("%d M5 TEST(S) FAILED\n", g_failures);
    return g_failures == 0 ? 0 : 1;
}
