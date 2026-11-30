#include "alarmpage.h"

#include <QComboBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

AlarmPage::AlarmPage(QWidget *parent)
    : PageBase(QStringLiteral("告警中心"),
               QStringLiteral("基于遥测数据判断的阈值告警；支持确认、备注与关闭。"),
               parent)
{
    auto *toolbar = new QHBoxLayout();
    toolbar->setSpacing(8);

    auto *levelFilter = new QComboBox(this);
    levelFilter->addItem(QStringLiteral("全部等级"));
    levelFilter->addItem(QStringLiteral("严重"));
    levelFilter->addItem(QStringLiteral("警告"));
    levelFilter->addItem(QStringLiteral("提示"));
    levelFilter->setEnabled(false);
    levelFilter->setToolTip(QStringLiteral("待告警数据接入后启用"));

    auto *confirmButton = new QPushButton(QStringLiteral("确认告警"), this);
    confirmButton->setEnabled(false);
    confirmButton->setToolTip(QStringLiteral("待告警数据接入后启用"));
    auto *noteButton = new QPushButton(QStringLiteral("添加备注"), this);
    noteButton->setEnabled(false);
    noteButton->setToolTip(QStringLiteral("待告警数据接入后启用"));

    toolbar->addWidget(levelFilter);
    toolbar->addWidget(confirmButton);
    toolbar->addWidget(noteButton);
    toolbar->addStretch();
    contentLayout()->addLayout(toolbar);

    auto *table = new QTableWidget(this);
    table->setColumnCount(7);
    table->setHorizontalHeaderLabels({QStringLiteral("时间"), QStringLiteral("设备ID"),
                                      QStringLiteral("房间"), QStringLiteral("等级"),
                                      QStringLiteral("原因"), QStringLiteral("状态"),
                                      QStringLiteral("备注")});
    table->setRowCount(0);
    table->verticalHeader()->setVisible(false);
    table->horizontalHeader()->setStretchLastSection(true);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setAlternatingRowColors(true);
    contentLayout()->addWidget(table, 1);

    auto *hint = new QLabel(
        QStringLiteral("暂无告警：当功率/电流超过阈值时，将在此产生告警记录。"),
        this);
    hint->setStyleSheet(QStringLiteral("color:#999999;"));
    contentLayout()->addWidget(hint);
}
