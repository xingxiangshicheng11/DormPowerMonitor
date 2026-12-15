#include "common/appconfig.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QSettings>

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

bool nearlyEqual(double a, double b)
{
    return std::fabs(a - b) < 1e-9;
}

} // namespace

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    const QString path = QDir::tempPath() + QStringLiteral("/dorm_config_test.ini");
    QFile::remove(path);

    AppConfig config(path);

    // 文件不存在时返回默认值
    const AppSettings defaults = config.load();
    check(defaults.listenPort == 9000, "default listen port 9000");
    check(defaults.offlineTimeoutSec == 15, "default offline timeout 15s");
    check(nearlyEqual(defaults.powerLimitW, 1000.0), "default power limit 1000W");
    check(nearlyEqual(defaults.currentLimitA, 5.0), "default current limit 5A");

    // 保存自定义值并重新读取
    AppSettings custom;
    custom.listenPort = 9100;
    custom.offlineTimeoutSec = 20;
    custom.powerLimitW = 1500.5;
    custom.currentLimitA = 8.5;
    QString error;
    check(config.save(custom, &error), "save config success");

    const AppSettings loaded = config.load();
    check(loaded.listenPort == 9100, "reload listen port");
    check(loaded.offlineTimeoutSec == 20, "reload offline timeout");
    check(nearlyEqual(loaded.powerLimitW, 1500.5), "reload power limit");
    check(nearlyEqual(loaded.currentLimitA, 8.5), "reload current limit");

    // 非法值回退默认
    {
        QSettings ini(path, QSettings::IniFormat);
        ini.setValue(QStringLiteral("network/listenPort"), 70000);
        ini.setValue(QStringLiteral("network/offlineTimeoutSec"), 0);
        ini.setValue(QStringLiteral("alarm/powerLimitW"), -1.0);
        ini.setValue(QStringLiteral("alarm/currentLimitA"), 0.0);
        ini.sync();
    }
    const AppSettings invalid = config.load();
    check(invalid.listenPort == 9000, "invalid port falls back");
    check(invalid.offlineTimeoutSec == 15, "invalid timeout falls back");
    check(nearlyEqual(invalid.powerLimitW, 1000.0), "invalid power falls back");
    check(nearlyEqual(invalid.currentLimitA, 5.0), "invalid current falls back");

    QFile::remove(path);

    if (g_failures == 0)
        std::printf("ALL CONFIG TESTS PASSED\n");
    else
        std::printf("%d CONFIG TEST(S) FAILED\n", g_failures);
    return g_failures == 0 ? 0 : 1;
}
