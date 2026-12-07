#include "common/protocol.h"
#include "models/devicemodel.h"
#include "network/clientsession.h"
#include "network/framecodec.h"
#include "network/tcpserver.h"
#include "services/deviceservice.h"

#include <QAbstractSocket>
#include <QCoreApplication>
#include <QElapsedTimer>
#include <QJsonObject>
#include <QTcpSocket>
#include <QThread>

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

} // namespace

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    DeviceModel model;
    DeviceService service(&model);
    TcpServer server;

    QObject::connect(&server, &TcpServer::messageReceived,
                     &service, &DeviceService::handleMessage);
    QObject::connect(&server, &TcpServer::sessionClosed,
                     &service, &DeviceService::handleSessionClosed);

    check(server.start(0), "server start on ephemeral port");
    check(server.isListening(), "server listening");
    const quint16 port = server.port();

    QTcpSocket client;
    client.connectToHost(QStringLiteral("127.0.0.1"), port);
    check(waitUntil([&] { return client.state() == QAbstractSocket::ConnectedState; }, 3000),
          "client connected");
    check(waitUntil([&] { return server.sessions().size() == 1; }, 3000),
          "server accepted 1 session");

    // 注册
    {
        QJsonObject payload;
        payload[field(Protocol::Field::Type)] = QStringLiteral("meter");

        QJsonObject reg;
        reg[field(Protocol::Field::DeviceId)] = QStringLiteral("A101");
        reg[field(Protocol::Field::Room)] = QStringLiteral("A101");
        reg[field(Protocol::Field::MsgType)] = QString::fromLatin1(Protocol::MsgType::Register);
        reg[field(Protocol::Field::Timestamp)] = 1.0;
        reg[field(Protocol::Field::Seq)] = 1;
        reg[field(Protocol::Field::Payload)] = payload;

        client.write(FrameCodec::encode(reg));
        client.flush();
    }
    check(waitUntil([&] { return model.rowCount() == 1; }, 3000), "device registered in model");
    if (model.rowCount() == 1)
        check(model.deviceAt(0).deviceId == QStringLiteral("A101") && model.deviceAt(0).online,
              "device online after register");

    // 遥测
    {
        QJsonObject payload;
        payload[field(Protocol::Field::Voltage)] = 220.5;
        payload[field(Protocol::Field::Current)] = 1.25;
        payload[field(Protocol::Field::Power)] = 275.6;
        payload[field(Protocol::Field::Energy)] = 12.8;

        QJsonObject telemetry;
        telemetry[field(Protocol::Field::DeviceId)] = QStringLiteral("A101");
        telemetry[field(Protocol::Field::MsgType)] = QString::fromLatin1(Protocol::MsgType::Telemetry);
        telemetry[field(Protocol::Field::Timestamp)] = 2.0;
        telemetry[field(Protocol::Field::Seq)] = 2;
        telemetry[field(Protocol::Field::Payload)] = payload;

        client.write(FrameCodec::encode(telemetry));
        client.flush();
    }
    check(waitUntil([&] { return model.rowCount() == 1
                                 && std::fabs(model.deviceAt(0).power - 275.6) < 1e-6; },
                    3000),
          "telemetry applied to model");
    if (model.rowCount() == 1)
        check(std::fabs(model.deviceAt(0).voltage - 220.5) < 1e-6
                  && std::fabs(model.deviceAt(0).current - 1.25) < 1e-6,
              "telemetry values correct");

    // 心跳
    {
        QJsonObject payload;
        payload[field(Protocol::Field::Status)] = QStringLiteral("online");

        QJsonObject heartbeat;
        heartbeat[field(Protocol::Field::DeviceId)] = QStringLiteral("A101");
        heartbeat[field(Protocol::Field::MsgType)] = QString::fromLatin1(Protocol::MsgType::Heartbeat);
        heartbeat[field(Protocol::Field::Timestamp)] = 3.0;
        heartbeat[field(Protocol::Field::Seq)] = 3;
        heartbeat[field(Protocol::Field::Payload)] = payload;

        client.write(FrameCodec::encode(heartbeat));
        client.flush();
        waitUntil([&] { return true; }, 200);
    }
    check(model.rowCount() == 1 && model.deviceAt(0).online, "heartbeat keeps device online");

    // 非法报文：不应崩溃
    {
        QByteArray bad;
        bad.resize(4);
        bad[0] = 0;
        bad[1] = 0;
        bad[2] = 0;
        bad[3] = 5; // 长度 5，但只给 2 字节 -> 半包；再补非法 JSON
        bad.append("{\"x");
        client.write(bad);
        client.flush();
        QCoreApplication::processEvents(QEventLoop::AllEvents, 100);
        client.write("}");
        client.flush();
        QCoreApplication::processEvents(QEventLoop::AllEvents, 100);
    }
    check(model.rowCount() == 1, "invalid frame did not crash");

    // 断开 -> 离线
    client.disconnectFromHost();
    check(waitUntil([&] { return model.rowCount() == 1 && !model.deviceAt(0).online; }, 3000),
          "device offline after disconnect");

    server.stop();

    if (g_failures == 0)
        std::printf("ALL NETWORK TESTS PASSED\n");
    else
        std::printf("%d NETWORK TEST(S) FAILED\n", g_failures);

    return g_failures == 0 ? 0 : 1;
}
