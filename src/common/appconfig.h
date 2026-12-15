#ifndef APPCONFIG_H
#define APPCONFIG_H

#include <QString>

#include "common/protocol.h"

// 持久化的运行设置
struct AppSettings
{
    int listenPort = Protocol::kDefaultPort;
    int offlineTimeoutSec = Protocol::kOfflineTimeoutMs / 1000;
    double powerLimitW = 1000.0;
    double currentLimitA = 5.0;
};

// 配置文件读写（INI 格式，位于 AppDataLocation/config.ini）。
class AppConfig
{
public:
    explicit AppConfig(const QString &filePath = QString());

    AppSettings load() const;
    bool save(const AppSettings &settings, QString *error = nullptr) const;

    QString filePath() const { return m_filePath; }
    static QString defaultFilePath();

private:
    QString m_filePath;
};

#endif // APPCONFIG_H
