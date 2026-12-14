#ifndef OVERVIEWPAGE_H
#define OVERVIEWPAGE_H

#include "pagebase.h"

class QLabel;

// 总览看板：系统级统计与当前状态
class OverviewPage : public PageBase
{
    Q_OBJECT

public:
    explicit OverviewPage(QWidget *parent = nullptr);

    void setDeviceStats(int online, int total, double totalEnergy);
    void setAlarmCount(int count);

private:
    QLabel *m_onlineValue = nullptr;
    QLabel *m_alarmValue = nullptr;
    QLabel *m_energyValue = nullptr;
    QLabel *m_roomValue = nullptr;
};

#endif // OVERVIEWPAGE_H
