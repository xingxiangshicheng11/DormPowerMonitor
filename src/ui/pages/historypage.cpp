#include "historypage.h"

#include <QComboBox>
#include <QDateTime>
#include <QDateTimeEdit>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

HistoryPage::HistoryPage(QWidget *parent)
    : PageBase(QStringLiteral("历史查询与导出"),
               QStringLiteral("按房间与时间范围查询历史遥测，并导出为 CSV / JSON。"),
               parent)
{
    auto *toolbar = new QHBoxLayout();
    toolbar->setSpacing(8);

    auto *roomFilter = new QComboBox(this);
    roomFilter->addItem(QStringLiteral("全部房间"));
    roomFilter->setEnabled(false);
    roomFilter->setToolTip(QStringLiteral("待设备接入后填充房间列表"));

    auto *startEdit = new QDateTimeEdit(this);
    startEdit->setDisplayFormat(QStringLiteral("yyyy-MM-dd HH:mm"));
    startEdit->setDateTime(QDateTime::currentDateTime().addDays(-1));
    startEdit->setEnabled(false);

    auto *endEdit = new QDateTimeEdit(this);
    endEdit->setDisplayFormat(QStringLiteral("yyyy-MM-dd HH:mm"));
    endEdit->setDateTime(QDateTime::currentDateTime());
    endEdit->setEnabled(false);

    auto *queryButton = new QPushButton(QStringLiteral("查询"), this);
    queryButton->setEnabled(false);
    queryButton->setToolTip(QStringLiteral("待数据库接入后启用"));

    auto *csvButton = new QPushButton(QStringLiteral("导出 CSV"), this);
    csvButton->setEnabled(false);
    csvButton->setToolTip(QStringLiteral("待数据库接入后启用"));
    auto *jsonButton = new QPushButton(QStringLiteral("导出 JSON"), this);
    jsonButton->setEnabled(false);
    jsonButton->setToolTip(QStringLiteral("待数据库接入后启用"));

    toolbar->addWidget(roomFilter);
    toolbar->addWidget(startEdit);
    toolbar->addWidget(endEdit);
    toolbar->addWidget(queryButton);
    toolbar->addWidget(csvButton);
    toolbar->addWidget(jsonButton);
    toolbar->addStretch();
    contentLayout()->addLayout(toolbar);

    auto *table = new QTableWidget(this);
    table->setColumnCount(7);
    table->setHorizontalHeaderLabels({QStringLiteral("时间"), QStringLiteral("设备ID"),
                                      QStringLiteral("房间"), QStringLiteral("电压(V)"),
                                      QStringLiteral("电流(A)"), QStringLiteral("功率(W)"),
                                      QStringLiteral("电量(kWh)")});
    table->setRowCount(0);
    table->verticalHeader()->setVisible(false);
    table->horizontalHeader()->setStretchLastSection(true);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setAlternatingRowColors(true);
    contentLayout()->addWidget(table, 1);

    auto *hint = new QLabel(
        QStringLiteral("暂无历史数据：遥测数据入库后可在此查询与导出。"),
        this);
    hint->setStyleSheet(QStringLiteral("color:#999999;"));
    contentLayout()->addWidget(hint);
}
