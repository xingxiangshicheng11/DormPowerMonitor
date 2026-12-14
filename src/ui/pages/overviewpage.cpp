#include "overviewpage.h"

#include <QFont>
#include <QFrame>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QListWidget>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

namespace {

QFrame *makeStatCard(const QString &caption, const QString &initialValue,
                     QLabel **valueOut, QWidget *parent)
{
    auto *card = new QFrame(parent);
    card->setObjectName(QStringLiteral("statCard"));
    card->setStyleSheet(QStringLiteral(
        "QFrame#statCard { background-color:#f5f7fa; border:1px solid #e0e5ee;"
        " border-radius:8px; }"));

    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(16, 14, 16, 14);
    layout->setSpacing(4);

    auto *value = new QLabel(initialValue, card);
    QFont valueFont = value->font();
    valueFont.setPointSize(valueFont.pointSize() + 10);
    valueFont.setBold(true);
    value->setFont(valueFont);
    value->setStyleSheet(QStringLiteral("color:#1f3864; border:none;"));

    auto *label = new QLabel(caption, card);
    label->setStyleSheet(QStringLiteral("color:#666666; border:none;"));

    layout->addWidget(value);
    layout->addWidget(label);

    if (valueOut)
        *valueOut = value;
    return card;
}

} // namespace

OverviewPage::OverviewPage(QWidget *parent)
    : PageBase(QStringLiteral("总览看板"),
               QStringLiteral("在线设备、告警与用电概况；数据来源为 TCP 遥测消息，接入后自动刷新。"),
               parent)
{
    auto *cards = new QHBoxLayout();
    cards->setSpacing(12);
    cards->addWidget(makeStatCard(QStringLiteral("在线设备"), QStringLiteral("0"),
                                  &m_onlineValue, this));
    cards->addWidget(makeStatCard(QStringLiteral("未确认告警"), QStringLiteral("0"),
                                  &m_alarmValue, this));
    cards->addWidget(makeStatCard(QStringLiteral("累计用电 (kWh)"), QStringLiteral("0.00"),
                                  &m_energyValue, this));
    cards->addWidget(makeStatCard(QStringLiteral("接入房间"), QStringLiteral("0"),
                                  &m_roomValue, this));
    contentLayout()->addLayout(cards);

    auto *statusGroup = new QGroupBox(QStringLiteral("系统状态"), this);
    auto *statusLayout = new QVBoxLayout(statusGroup);
    auto *statusHint = new QLabel(
        QStringLiteral("等待设备接入… 启动模拟器后，12 个房间节点将通过 TCP 注册并上报遥测数据。"),
        statusGroup);
    statusHint->setWordWrap(true);
    statusHint->setStyleSheet(QStringLiteral("color:#555555;"));
    statusLayout->addWidget(statusHint);
    contentLayout()->addWidget(statusGroup);

    auto *rankGroup = new QGroupBox(QStringLiteral("房间用电排行（平均功率 Top 5）"), this);
    auto *rankLayout = new QVBoxLayout(rankGroup);
    m_rankTable = new QTableWidget(0, 4, rankGroup);
    m_rankTable->setHorizontalHeaderLabels({QStringLiteral("排名"), QStringLiteral("房间"),
                                            QStringLiteral("平均功率(W)"),
                                            QStringLiteral("采样数")});
    m_rankTable->verticalHeader()->setVisible(false);
    m_rankTable->horizontalHeader()->setStretchLastSection(true);
    m_rankTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_rankTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_rankTable->setSelectionMode(QAbstractItemView::NoSelection);
    m_rankTable->setMaximumHeight(170);
    rankLayout->addWidget(m_rankTable);
    contentLayout()->addWidget(rankGroup);

    auto *alarmGroup = new QGroupBox(QStringLiteral("最近告警"), this);
    auto *alarmLayout = new QVBoxLayout(alarmGroup);
    auto *alarmList = new QListWidget(alarmGroup);
    alarmList->addItem(QStringLiteral("暂无告警（阈值告警将在数据接入后产生）"));
    alarmLayout->addWidget(alarmList);
    contentLayout()->addWidget(alarmGroup, 1);
}

void OverviewPage::setDeviceStats(int online, int total, double totalEnergy)
{
    if (m_onlineValue)
        m_onlineValue->setText(QString::number(online));
    if (m_roomValue)
        m_roomValue->setText(QString::number(total));
    if (m_energyValue)
        m_energyValue->setText(QString::number(totalEnergy, 'f', 2));
}

void OverviewPage::setAlarmCount(int count)
{
    if (m_alarmValue)
        m_alarmValue->setText(QString::number(count));
}

void OverviewPage::setRanking(const QVector<RoomRankRecord> &ranking)
{
    if (!m_rankTable)
        return;
    m_rankTable->setRowCount(0);
    for (int i = 0; i < ranking.size(); ++i) {
        const RoomRankRecord &record = ranking.at(i);
        const int row = m_rankTable->rowCount();
        m_rankTable->insertRow(row);
        m_rankTable->setItem(row, 0, new QTableWidgetItem(QString::number(i + 1)));
        m_rankTable->setItem(row, 1, new QTableWidgetItem(record.room));
        m_rankTable->setItem(row, 2,
                             new QTableWidgetItem(QString::number(record.avgPower, 'f', 1)));
        m_rankTable->setItem(row, 3, new QTableWidgetItem(QString::number(record.samples)));
    }
}
