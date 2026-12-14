#ifndef OVERVIEWPAGE_H
#define OVERVIEWPAGE_H

#include <QVector>

#include "database/telemetryrepository.h"
#include "pagebase.h"

class QLabel;
class QTableWidget;

// 总览看板：系统级统计与当前状态
class OverviewPage : public PageBase
{
    Q_OBJECT

public:
    explicit OverviewPage(QWidget *parent = nullptr);

    void setDeviceStats(int online, int total, double totalEnergy);
    void setAlarmCount(int count);
    void setRanking(const QVector<RoomRankRecord> &ranking);

private:
    QLabel *m_onlineValue = nullptr;
    QLabel *m_alarmValue = nullptr;
    QLabel *m_energyValue = nullptr;
    QLabel *m_roomValue = nullptr;
    QTableWidget *m_rankTable = nullptr;
};

#endif // OVERVIEWPAGE_H
