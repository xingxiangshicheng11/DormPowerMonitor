#include "historypage.h"

#include <QComboBox>
#include <QDateTime>
#include <QDateTimeEdit>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

HistoryPage::HistoryPage(QWidget *parent)
    : PageBase(QStringLiteral("历史查询与导出"),
               QStringLiteral("按房间与时间范围查询历史遥测；导出功能在后续阶段接入。"),
               parent)
{
    auto *toolbar = new QHBoxLayout();
    toolbar->setSpacing(8);

    m_roomFilter = new QComboBox(this);
    m_roomFilter->addItem(QStringLiteral("全部房间"));
    m_roomFilter->setMinimumWidth(140);

    m_startEdit = new QDateTimeEdit(this);
    m_startEdit->setDisplayFormat(QStringLiteral("yyyy-MM-dd HH:mm"));
    m_startEdit->setDateTime(QDateTime::currentDateTime().addDays(-1));

    m_endEdit = new QDateTimeEdit(this);
    m_endEdit->setDisplayFormat(QStringLiteral("yyyy-MM-dd HH:mm"));
    m_endEdit->setDateTime(QDateTime::currentDateTime().addDays(1));

    m_queryButton = new QPushButton(QStringLiteral("查询"), this);
    m_csvButton = new QPushButton(QStringLiteral("导出 CSV"), this);
    m_csvButton->setEnabled(false);
    m_csvButton->setToolTip(QStringLiteral("待导出阶段实现"));
    m_jsonButton = new QPushButton(QStringLiteral("导出 JSON"), this);
    m_jsonButton->setEnabled(false);
    m_jsonButton->setToolTip(QStringLiteral("待导出阶段实现"));

    toolbar->addWidget(m_roomFilter);
    toolbar->addWidget(m_startEdit);
    toolbar->addWidget(m_endEdit);
    toolbar->addWidget(m_queryButton);
    toolbar->addWidget(m_csvButton);
    toolbar->addWidget(m_jsonButton);
    toolbar->addStretch();
    contentLayout()->addLayout(toolbar);

    m_table = new QTableWidget(this);
    m_table->setColumnCount(7);
    m_table->setHorizontalHeaderLabels({QStringLiteral("时间"), QStringLiteral("设备ID"),
                                        QStringLiteral("房间"), QStringLiteral("电压(V)"),
                                        QStringLiteral("电流(A)"), QStringLiteral("功率(W)"),
                                        QStringLiteral("电量(kWh)")});
    m_table->setRowCount(0);
    m_table->verticalHeader()->setVisible(false);
    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setAlternatingRowColors(true);
    contentLayout()->addWidget(m_table, 1);

    m_hintLabel = new QLabel(
        QStringLiteral("暂无历史数据：点击\"查询\"读取数据库中的历史遥测。"), this);
    m_hintLabel->setStyleSheet(QStringLiteral("color:#999999;"));
    contentLayout()->addWidget(m_hintLabel);

    connect(m_queryButton, &QPushButton::clicked, this, &HistoryPage::onQueryClicked);
}

void HistoryPage::setRooms(const QStringList &rooms)
{
    const QString current = m_roomFilter->currentText();
    m_roomFilter->blockSignals(true);
    m_roomFilter->clear();
    m_roomFilter->addItem(QStringLiteral("全部房间"));
    m_roomFilter->addItems(rooms);
    const int index = m_roomFilter->findText(current);
    if (index >= 0)
        m_roomFilter->setCurrentIndex(index);
    m_roomFilter->blockSignals(false);
}

void HistoryPage::setHistory(const QVector<TelemetryRecord> &records)
{
    m_table->setRowCount(0);
    for (const TelemetryRecord &record : records) {
        const int row = m_table->rowCount();
        m_table->insertRow(row);
        m_table->setItem(row, 0, new QTableWidgetItem(
            QDateTime::fromMSecsSinceEpoch(record.ts)
                .toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"))));
        m_table->setItem(row, 1, new QTableWidgetItem(record.deviceId));
        m_table->setItem(row, 2, new QTableWidgetItem(record.room));
        m_table->setItem(row, 3, new QTableWidgetItem(QString::number(record.voltage, 'f', 1)));
        m_table->setItem(row, 4, new QTableWidgetItem(QString::number(record.current, 'f', 2)));
        m_table->setItem(row, 5, new QTableWidgetItem(QString::number(record.power, 'f', 1)));
        m_table->setItem(row, 6, new QTableWidgetItem(QString::number(record.energy, 'f', 3)));
    }

    if (m_table->rowCount() == 0)
        m_hintLabel->setText(QStringLiteral("该条件下没有历史记录。"));
    else
        m_hintLabel->setText(QStringLiteral("共 %1 条历史记录").arg(m_table->rowCount()));
}

void HistoryPage::onQueryClicked()
{
    const QString room = m_roomFilter->currentIndex() == 0
                             ? QString()
                             : m_roomFilter->currentText();
    emit queryRequested(room, m_startEdit->dateTime(), m_endEdit->dateTime());
}
