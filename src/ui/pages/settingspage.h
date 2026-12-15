#ifndef SETTINGSPAGE_H
#define SETTINGSPAGE_H

#include "pagebase.h"

class QDoubleSpinBox;
class QSpinBox;

// 系统设置：监听端口、离线超时、告警阈值；保存后写入配置文件并立即生效。
class SettingsPage : public PageBase
{
    Q_OBJECT

public:
    explicit SettingsPage(QWidget *parent = nullptr);

    void setValues(int listenPort, int offlineTimeoutSec,
                   double powerLimitW, double currentLimitA);

signals:
    void applyRequested(int listenPort, int offlineTimeoutSec,
                        double powerLimitW, double currentLimitA);

private slots:
    void onApplyClicked();

private:
    QSpinBox *m_portSpin = nullptr;
    QSpinBox *m_timeoutSpin = nullptr;
    QDoubleSpinBox *m_powerSpin = nullptr;
    QDoubleSpinBox *m_currentSpin = nullptr;
};

#endif // SETTINGSPAGE_H
