#include "models/devicemodel.h"
#include "network/clientsession.h"
#include "network/tcpserver.h"
#include "services/deviceservice.h"
#include "tcpclient.h"
#include "virtualdevice.h"

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QThread>
#include <QVector>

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

int onlineCount(const DeviceModel &model)
{
    int online = 0;
    const QVector<DeviceInfo> devices = model.devices();
    for (const DeviceInfo &device : devices) {
        if (device.online)
            ++online;
    }
    return online;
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

    check(server.start(0), "monitor server started");

    TcpClient client;
    client.start(QStringLiteral("127.0.0.1"), server.port());
    check(waitUntil([&] { return client.isConnected(); }, 3000),
          "simulator client connected");

    // 创建 12 个虚拟设备并注册
    QVector<VirtualDevice> devices;
    for (int i = 0; i < 12; ++i) {
        const QString id = QStringLiteral("A%1").arg(101 + i);
        devices.append(VirtualDevice(id, id, 0.4 + i * 0.12));
    }
    for (VirtualDevice &device : devices)
        client.sendMessage(device.registerMessage());

    // 两轮遥测上报
    for (int round = 0; round < 2; ++round) {
        for (VirtualDevice &device : devices) {
            device.step(2.0);
            client.sendMessage(device.telemetryMessage());
        }
        QCoreApplication::processEvents(QEventLoop::AllEvents, 50);
        QThread::msleep(20);
    }

    check(waitUntil([&] { return model.rowCount() == 12; }, 3000),
          "12 devices registered in model");
    check(waitUntil([&] { return onlineCount(model) == 12; }, 3000),
          "12 devices online");

    bool powerReceived = false;
    for (const DeviceInfo &device : model.devices()) {
        if (device.power > 0.0)
            powerReceived = true;
    }
    check(powerReceived, "telemetry values received from devices");

    // 断开 -> 该连接下所有设备离线
    client.stop();
    check(waitUntil([&] { return onlineCount(model) == 0; }, 3000),
          "all devices offline after disconnect");

    server.stop();

    if (g_failures == 0)
        std::printf("ALL E2E TESTS PASSED\n");
    else
        std::printf("%d E2E TEST(S) FAILED\n", g_failures);

    return g_failures == 0 ? 0 : 1;
}
