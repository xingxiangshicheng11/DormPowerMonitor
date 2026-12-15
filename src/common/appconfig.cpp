#include "appconfig.h"

#include <QDir>
#include <QSettings>
#include <QStandardPaths>

AppConfig::AppConfig(const QString &filePath)
    : m_filePath(filePath.isEmpty() ? defaultFilePath() : filePath)
{
}

QString AppConfig::defaultFilePath()
{
    QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (dir.isEmpty())
        dir = QDir::currentPath();
    QDir().mkpath(dir);
    return dir + QStringLiteral("/config.ini");
}

AppSettings AppConfig::load() const
{
    AppSettings settings;
    QSettings ini(m_filePath, QSettings::IniFormat);

    const int port = ini.value(QStringLiteral("network/listenPort"), settings.listenPort).toInt();
    settings.listenPort = (port >= 1 && port <= 65535) ? port : Protocol::kDefaultPort;

    const int timeout =
        ini.value(QStringLiteral("network/offlineTimeoutSec"), settings.offlineTimeoutSec).toInt();
    settings.offlineTimeoutSec = (timeout >= 1 && timeout <= 3600)
                                     ? timeout
                                     : (Protocol::kOfflineTimeoutMs / 1000);

    const double power =
        ini.value(QStringLiteral("alarm/powerLimitW"), settings.powerLimitW).toDouble();
    settings.powerLimitW = (power > 0.0) ? power : 1000.0;

    const double current =
        ini.value(QStringLiteral("alarm/currentLimitA"), settings.currentLimitA).toDouble();
    settings.currentLimitA = (current > 0.0) ? current : 5.0;

    return settings;
}

bool AppConfig::save(const AppSettings &settings, QString *error) const
{
    QSettings ini(m_filePath, QSettings::IniFormat);
    ini.setValue(QStringLiteral("network/listenPort"), settings.listenPort);
    ini.setValue(QStringLiteral("network/offlineTimeoutSec"), settings.offlineTimeoutSec);
    ini.setValue(QStringLiteral("alarm/powerLimitW"), settings.powerLimitW);
    ini.setValue(QStringLiteral("alarm/currentLimitA"), settings.currentLimitA);
    ini.sync();

    if (ini.status() != QSettings::NoError) {
        if (error)
            *error = QStringLiteral("配置文件写入失败：") + m_filePath;
        return false;
    }
    return true;
}
