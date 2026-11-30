#ifndef SETTINGSPAGE_H
#define SETTINGSPAGE_H

#include "pagebase.h"

// 系统设置：监听端口、心跳周期、告警阈值
class SettingsPage : public PageBase
{
    Q_OBJECT

public:
    explicit SettingsPage(QWidget *parent = nullptr);
};

#endif // SETTINGSPAGE_H
