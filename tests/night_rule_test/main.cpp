#include "database/alarmrepository.h"
#include "database/databasemanager.h"
#include "services/alarmservice.h"

#include <QCoreApplication>
#include <QDate>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QTime>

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

DeviceInfo makeDevice(const QString &id, double power, const QDateTime &ts)
{
    DeviceInfo info;
    info.deviceId = id;
    info.room = id;
    info.power = power;
    info.current = 0.5;
    info.online = true;
    info.lastSeen = ts;
    return info;
}

int countByCode(const QVector<AlarmRecord> &alarms, const QString &code)
{
    int count = 0;
    for (const AlarmRecord &alarm : alarms) {
        if (alarm.code == code)
            ++count;
    }
    return count;
}

} // namespace

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    const QString dbPath = QDir::tempPath() + QStringLiteral("/dorm_night_rule_test.db");
    QFile::remove(dbPath);

    DatabaseManager db;
    QString error;
    check(db.open(dbPath, &error), "open database");

    AlarmRepository repo(&db);
    AlarmService service(&repo);

    const QDateTime day(QDate::currentDate(), QTime(12, 0));
    const QDateTime night(QDate::currentDate(), QTime(23, 30));

    // 夜间突增：A101 100W -> 300W（夜间）应触发
    service.checkTelemetry(makeDevice(QStringLiteral("A101"), 100.0, night));
    service.checkTelemetry(makeDevice(QStringLiteral("A101"), 300.0, night.addSecs(2)));
    check(countByCode(repo.queryAll(), QStringLiteral("NIGHT_SURGE")) == 1,
          "night power surge raises NIGHT_SURGE");

    // 同样的功率变化发生在白天不应触发
    service.checkTelemetry(makeDevice(QStringLiteral("A103"), 100.0, day));
    service.checkTelemetry(makeDevice(QStringLiteral("A103"), 300.0, day.addSecs(2)));
    check(countByCode(repo.queryAll(), QStringLiteral("NIGHT_SURGE")) == 1,
          "daytime surge does not raise night alarm");

    // 夜间持续高功率：连续 5 次 > 300W 才触发
    for (int i = 0; i < 4; ++i)
        service.checkTelemetry(makeDevice(QStringLiteral("A102"), 350.0, night.addSecs(10 + i)));
    check(countByCode(repo.queryAll(), QStringLiteral("NIGHT_LONG_HIGH")) == 0,
          "no long-high alarm before 5 consecutive samples");
    service.checkTelemetry(makeDevice(QStringLiteral("A102"), 350.0, night.addSecs(20)));
    check(countByCode(repo.queryAll(), QStringLiteral("NIGHT_LONG_HIGH")) == 1,
          "night long-high raises after 5 consecutive samples");

    // 白天连续高功率不触发夜间规则
    for (int i = 0; i < 5; ++i)
        service.checkTelemetry(makeDevice(QStringLiteral("A104"), 350.0, day.addSecs(10 + i)));
    check(countByCode(repo.queryAll(), QStringLiteral("NIGHT_LONG_HIGH")) == 1,
          "daytime long-high does not raise night alarm");

    // 夜间正常低功率不告警
    const int before = repo.queryAll().size();
    for (int i = 0; i < 5; ++i)
        service.checkTelemetry(makeDevice(QStringLiteral("A105"), 80.0, night.addSecs(30 + i)));
    check(repo.queryAll().size() == before, "normal low power at night raises no alarm");

    // 夜间暂降后重新累计：A106 连续 4 次高功率 + 1 次低功率 + 1 次高功率，不应触发
    for (int i = 0; i < 4; ++i)
        service.checkTelemetry(makeDevice(QStringLiteral("A106"), 350.0, night.addSecs(40 + i)));
    service.checkTelemetry(makeDevice(QStringLiteral("A106"), 80.0, night.addSecs(45)));
    service.checkTelemetry(makeDevice(QStringLiteral("A106"), 350.0, night.addSecs(46)));
    check(countByCode(repo.queryAll(), QStringLiteral("NIGHT_LONG_HIGH")) == 1,
          "low power resets long-high streak");

    db.close();
    QFile::remove(dbPath);

    if (g_failures == 0)
        std::printf("ALL NIGHT RULE TESTS PASSED\n");
    else
        std::printf("%d NIGHT RULE TEST(S) FAILED\n", g_failures);
    return g_failures == 0 ? 0 : 1;
}
