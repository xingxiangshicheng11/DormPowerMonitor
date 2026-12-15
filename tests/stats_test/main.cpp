#include "database/databasemanager.h"
#include "database/telemetryrepository.h"
#include "services/statisticsservice.h"

#include <QCoreApplication>
#include <QDate>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QTime>

#include <cmath>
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

qint64 tsAt(int hour, int minute)
{
    return QDateTime(QDate::currentDate(), QTime(hour, minute)).toMSecsSinceEpoch();
}

} // namespace

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    // 时段划分边界
    check(StatisticsService::periodForHour(6) == QStringLiteral("谷"), "hour 6 -> valley");
    check(StatisticsService::periodForHour(7) == QStringLiteral("平"), "hour 7 -> flat");
    check(StatisticsService::periodForHour(8) == QStringLiteral("峰"), "hour 8 -> peak");
    check(StatisticsService::periodForHour(10) == QStringLiteral("峰"), "hour 10 -> peak");
    check(StatisticsService::periodForHour(11) == QStringLiteral("平"), "hour 11 -> flat");
    check(StatisticsService::periodForHour(17) == QStringLiteral("平"), "hour 17 -> flat");
    check(StatisticsService::periodForHour(18) == QStringLiteral("峰"), "hour 18 -> peak");
    check(StatisticsService::periodForHour(21) == QStringLiteral("峰"), "hour 21 -> peak");
    check(StatisticsService::periodForHour(22) == QStringLiteral("平"), "hour 22 -> flat");
    check(StatisticsService::periodForHour(23) == QStringLiteral("谷"), "hour 23 -> valley");

    const QString dbPath = QDir::tempPath() + QStringLiteral("/dorm_stats_test.db");
    QFile::remove(dbPath);

    DatabaseManager db;
    QString error;
    check(db.open(dbPath, &error), "open database");

    TelemetryRepository repo(&db);
    StatisticsService stats(&repo);

    // 构造 04:00~20:00 的测试数据（本地时间）
    const qint64 t02 = tsAt(2, 0);
    const qint64 t03 = tsAt(3, 0);
    const qint64 t10 = tsAt(10, 0);
    const qint64 t1010 = tsAt(10, 10);
    const qint64 t14 = tsAt(14, 0);
    const qint64 t1900 = tsAt(19, 0);
    const qint64 t1910 = tsAt(19, 10);

    repo.insert(QStringLiteral("A101"), QStringLiteral("A101"), t02, 220.0, 0.45, 100.0, 0.6);
    repo.insert(QStringLiteral("A101"), QStringLiteral("A101"), t03, 220.0, 0.68, 150.0, 0.9);
    repo.insert(QStringLiteral("A101"), QStringLiteral("A101"), t10, 220.0, 1.36, 300.0, 1.0);
    repo.insert(QStringLiteral("A101"), QStringLiteral("A101"), t1010, 220.0, 2.27, 500.0, 1.5);
    repo.insert(QStringLiteral("A101"), QStringLiteral("A101"), t14, 220.0, 0.91, 200.0, 2.0);
    repo.insert(QStringLiteral("A102"), QStringLiteral("A102"), t1900, 220.0, 3.64, 800.0, 0.2);
    repo.insert(QStringLiteral("A102"), QStringLiteral("A102"), t1910, 220.0, 4.55, 1000.0, 0.7);

    const QDateTime start(QDate::currentDate(), QTime(0, 0));
    const QDateTime end = start.addDays(1);
    const QVector<TimeOfUseStat> result = stats.timeOfUseStats(start, end, &error);
    check(result.size() == 3, "three periods returned");
    if (result.size() == 3) {
        check(result[0].period == QStringLiteral("峰") && result[1].period == QStringLiteral("平")
                  && result[2].period == QStringLiteral("谷"),
              "period order peak/flat/valley");

        // 峰：A101 10:00(300)、10:10(500)，A102 19:00(800)、19:10(1000)
        check(result[0].samples == 4
                  && std::fabs(result[0].avgPower - 650.0) < 1e-6
                  && std::fabs(result[0].maxPower - 1000.0) < 1e-6
                  && std::fabs(result[0].energy - 1.1) < 1e-6,
              "peak statistics correct");
        // 平：A101 14:00(200)
        check(result[1].samples == 1
                  && std::fabs(result[1].avgPower - 200.0) < 1e-6
                  && std::fabs(result[1].maxPower - 200.0) < 1e-6
                  && std::fabs(result[1].energy - 0.5) < 1e-6,
              "flat statistics correct");
        // 谷：A101 02:00(100)、03:00(150)
        check(result[2].samples == 2
                  && std::fabs(result[2].avgPower - 125.0) < 1e-6
                  && std::fabs(result[2].maxPower - 150.0) < 1e-6
                  && std::fabs(result[2].energy - 0.3) < 1e-6,
              "valley statistics correct");
    }

    // 空范围
    error.clear();
    const QVector<TimeOfUseStat> empty =
        stats.timeOfUseStats(start.addDays(-30), start.addDays(-29), &error);
    check(empty.size() == 3 && empty[0].samples == 0 && empty[1].samples == 0
              && empty[2].samples == 0,
          "empty range returns zero stats");

    db.close();
    QFile::remove(dbPath);

    if (g_failures == 0)
        std::printf("ALL STATS TESTS PASSED\n");
    else
        std::printf("%d STATS TEST(S) FAILED\n", g_failures);
    return g_failures == 0 ? 0 : 1;
}
