#ifndef ALARMPAGE_H
#define ALARMPAGE_H

#include "pagebase.h"

// 告警中心（列表与确认，数据接入后填充）
class AlarmPage : public PageBase
{
    Q_OBJECT

public:
    explicit AlarmPage(QWidget *parent = nullptr);
};

#endif // ALARMPAGE_H
