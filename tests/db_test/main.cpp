#include "database/alarmrepository.h"
#include "database/commandrepository.h"
#include "database/databasemanager.h"
#include "database/devicerepository.h"
#include "database/logrepository.h"
#include "database/telemetryrepository.h"
#include "services/alarmservice.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QStringList>

#include <cstdio>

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

} // namespace

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    const QString dbPath = QDir::tempPath() + QStringLiteral("/dormpower_test.db");
    QFile::remove(dbPath);

    {
        DatabaseManager db;
        QString error;
        check(db.open(dbPath, &error) && db.isOpen(), "open database and create schema");

        DeviceRepository deviceRepo(&db);
        TelemetryRepository telemetryRepo(&db);
        AlarmRepository alarmRepo(&db);
        CommandRepository commandRepo(&db);
        LogRepository logRepo(&db);

        // 设备写入/读取
        const qint64 now = QDateTime::currentMSecsSinceEpoch();
        DeviceInfo device;
        device.deviceId = QStringLiteral("A101");
        device.room = QStringLiteral("A101");
        device.online = true;
        device.voltage = 220.5;
        device.current = 1.25;
        device.power = 275.6;
        device.energy = 12.8;
        device.lastSeen = QDateTime::fromMSecsSinceEpoch(now);

        check(deviceRepo.upsertDevice(device, &error), "device upsert");
        const QVector<DeviceInfo> loaded = deviceRepo.loadDevices(&error);
        check(loaded.size() == 1 && loaded.first().deviceId == QStringLiteral("A101")
                  && loaded.first().online,
              "device loaded from database");

        // 遥测写入/查询
        check(telemetryRepo.insert(QStringLiteral("A101"), QStringLiteral("A101"), now + 1, 220.0, 1.0, 220.0, 0.1, &error), "telemetry insert 1");
        check(telemetryRepo.insert(QStringLiteral("A101"), QStringLiteral("A101"), now + 2, 221.0, 1.1, 243.1, 0.2, &error), "telemetry insert 2");
        check(telemetryRepo.insert(QStringLiteral("A102"), QStringLiteral("A102"), now + 3, 219.0, 0.9, 197.1, 0.3, &error), "telemetry insert 3");

        const QVector<TelemetryRecord> a101 = telemetryRepo.query(QStringLiteral("A101"), now - 1000, now + 100000);
        check(a101.size() == 2, "telemetry query by room");
        const QStringList rooms = telemetryRepo.distinctRooms();
        check(rooms.contains(QStringLiteral("A101")) && rooms.contains(QStringLiteral("A102")),
              "distinct rooms");

        // 告警：阈值触发、冷却去重、确认、备注、关闭
        AlarmService alarmService(&alarmRepo);
        DeviceInfo over = device;
        over.power = 2000.0;
        over.current = 1.0;
        alarmService.checkTelemetry(over);
        check(alarmRepo.queryAll().size() == 1, "alarm raised on over power");
        check(alarmRepo.unconfirmedCount() == 1, "unconfirmed alarm count");

        alarmService.checkTelemetry(over);
        check(alarmRepo.queryAll().size() == 1, "alarm cooldown prevents duplicate");

        const QVector<AlarmRecord> alarms = alarmRepo.queryAll();
        const int alarmId = alarms.isEmpty() ? -1 : alarms.first().id;
        check(alarmService.confirmAlarm(alarmId, QStringLiteral("已处理")), "alarm confirm");
        check(alarmRepo.unconfirmedCount() == 0, "unconfirmed count after confirm");
        check(alarmService.updateNote(alarmId, QStringLiteral("新备注")), "alarm note update");
        check(alarmService.closeAlarm(alarmId), "alarm close");

        // 命令与日志
        check(commandRepo.insert(QStringLiteral("A101"), QStringLiteral("reset"), QStringLiteral("{}"), 100, QStringLiteral("sent"), now, &error), "command insert");
        check(commandRepo.updateAck(QStringLiteral("A101"), 100, QStringLiteral("ack"), QStringLiteral("ok"), QString(), now + 10, &error), "command ack update");
        check(logRepo.insert(now, QStringLiteral("sys"), QString(), QStringLiteral("test log"), true, &error), "log insert");
    }

    // 重新打开，验证持久化
    {
        DatabaseManager db2;
        QString error;
        check(db2.open(dbPath, &error), "reopen database");

        DeviceRepository deviceRepo(&db2);
        TelemetryRepository telemetryRepo(&db2);
        AlarmRepository alarmRepo(&db2);

        check(deviceRepo.loadDevices(&error).size() == 1, "device persisted after reopen");
        check(telemetryRepo.query(QString(), 0, QDateTime::currentMSecsSinceEpoch() + 100000).size() == 3,
              "telemetry persisted after reopen");
        const QVector<AlarmRecord> alarms = alarmRepo.queryAll();
        check(alarms.size() == 1 && alarms.first().confirmed && alarms.first().closed
                  && alarms.first().note == QStringLiteral("新备注"),
              "alarm persisted with confirm/note/close");

        db2.close();
    }

    QFile::remove(dbPath);

    if (g_failures == 0)
        std::printf("ALL DB TESTS PASSED\n");
    else
        std::printf("%d DB TEST(S) FAILED\n", g_failures);
    return g_failures == 0 ? 0 : 1;
}
