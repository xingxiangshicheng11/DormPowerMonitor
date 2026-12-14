#include "alarmpage.h"

#include <QBrush>
#include <QColor>
#include <QComboBox>
#include <QDateTime>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

AlarmPage::AlarmPage(QWidget *parent)
    : PageBase(QStringLiteral("告警中心"),
               QStringLiteral("基于遥测数据判断的阈值告警；支持确认、备注与关闭。"),
               parent)
{
    auto *toolbar = new QHBoxLayout();
    toolbar->setSpacing(8);

    m_levelFilter = new QComboBox(this);
    m_levelFilter->addItem(QStringLiteral("全部等级"));
    m_levelFilter->addItem(QStringLiteral("严重"));
    m_levelFilter->addItem(QStringLiteral("警告"));
    m_levelFilter->addItem(QStringLiteral("提示"));

    auto *confirmButton = new QPushButton(QStringLiteral("确认告警"), this);
    auto *noteButton = new QPushButton(QStringLiteral("修改备注"), this);
    auto *closeButton = new QPushButton(QStringLiteral("关闭告警"), this);

    toolbar->addWidget(m_levelFilter);
    toolbar->addWidget(confirmButton);
    toolbar->addWidget(noteButton);
    toolbar->addWidget(closeButton);
    toolbar->addStretch();
    contentLayout()->addLayout(toolbar);

    m_table = new QTableWidget(this);
    m_table->setColumnCount(7);
    m_table->setHorizontalHeaderLabels({QStringLiteral("时间"), QStringLiteral("设备ID"),
                                        QStringLiteral("房间"), QStringLiteral("等级"),
                                        QStringLiteral("原因"), QStringLiteral("状态"),
                                        QStringLiteral("备注")});
    m_table->setRowCount(0);
    m_table->verticalHeader()->setVisible(false);
    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setAlternatingRowColors(true);
    contentLayout()->addWidget(m_table, 1);

    m_hintLabel = new QLabel(
        QStringLiteral("暂无告警：当功率/电流超过阈值时，将在此产生告警记录。"), this);
    m_hintLabel->setStyleSheet(QStringLiteral("color:#999999;"));
    contentLayout()->addWidget(m_hintLabel);

    connect(m_levelFilter, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int) { applyFilter(); });
    connect(confirmButton, &QPushButton::clicked, this, &AlarmPage::onConfirmClicked);
    connect(noteButton, &QPushButton::clicked, this, &AlarmPage::onNoteClicked);
    connect(closeButton, &QPushButton::clicked, this, &AlarmPage::onCloseClicked);
}

void AlarmPage::setAlarms(const QVector<AlarmRecord> &alarms)
{
    m_alarms = alarms;
    applyFilter();
}

void AlarmPage::applyFilter()
{
    const QString level = m_levelFilter->currentIndex() == 0
                              ? QString()
                              : m_levelFilter->currentText();

    m_table->setRowCount(0);
    for (const AlarmRecord &alarm : m_alarms) {
        if (!level.isEmpty() && alarm.level != level)
            continue;

        const int row = m_table->rowCount();
        m_table->insertRow(row);

        auto *timeItem = new QTableWidgetItem(
            QDateTime::fromMSecsSinceEpoch(alarm.ts)
                .toString(QStringLiteral("yyyy-MM-dd HH:mm:ss")));
        timeItem->setData(Qt::UserRole, alarm.id);
        m_table->setItem(row, 0, timeItem);
        m_table->setItem(row, 1, new QTableWidgetItem(alarm.deviceId));
        m_table->setItem(row, 2, new QTableWidgetItem(alarm.room));

        auto *levelItem = new QTableWidgetItem(alarm.level);
        if (alarm.level == QStringLiteral("严重"))
            levelItem->setForeground(QBrush(QColor(QStringLiteral("#c62828"))));
        else if (alarm.level == QStringLiteral("警告"))
            levelItem->setForeground(QBrush(QColor(QStringLiteral("#ef6c00"))));
        m_table->setItem(row, 3, levelItem);

        m_table->setItem(row, 4, new QTableWidgetItem(
            QStringLiteral("%1（%2 / 阈值 %3）")
                .arg(alarm.message)
                .arg(alarm.value, 0, 'f', 2)
                .arg(alarm.threshold, 0, 'f', 2)));

        QString status;
        if (alarm.closed)
            status = QStringLiteral("已关闭");
        else if (alarm.confirmed)
            status = QStringLiteral("已确认");
        else
            status = QStringLiteral("未确认");
        m_table->setItem(row, 5, new QTableWidgetItem(status));
        m_table->setItem(row, 6, new QTableWidgetItem(alarm.note));
    }

    m_hintLabel->setVisible(m_table->rowCount() == 0);
    m_hintLabel->setText(m_table->rowCount() == 0
                             ? QStringLiteral("暂无告警：当功率/电流超过阈值时，将在此产生告警记录。")
                             : QStringLiteral("共 %1 条告警").arg(m_table->rowCount()));
}

int AlarmPage::selectedAlarmId() const
{
    const int row = m_table->currentRow();
    if (row < 0)
        return -1;
    QTableWidgetItem *item = m_table->item(row, 0);
    return item ? item->data(Qt::UserRole).toInt() : -1;
}

QString AlarmPage::selectedNote() const
{
    const int row = m_table->currentRow();
    if (row < 0)
        return QString();
    QTableWidgetItem *item = m_table->item(row, 6);
    return item ? item->text() : QString();
}

void AlarmPage::onConfirmClicked()
{
    const int id = selectedAlarmId();
    if (id < 0) {
        QMessageBox::information(this, QStringLiteral("提示"),
                                 QStringLiteral("请先选择一条告警"));
        return;
    }
    const QString note = QInputDialog::getText(
        this, QStringLiteral("确认告警"), QStringLiteral("备注（可留空）："),
        QLineEdit::Normal, selectedNote());
    emit confirmRequested(id, note);
}

void AlarmPage::onNoteClicked()
{
    const int id = selectedAlarmId();
    if (id < 0) {
        QMessageBox::information(this, QStringLiteral("提示"),
                                 QStringLiteral("请先选择一条告警"));
        return;
    }
    const QString note = QInputDialog::getText(
        this, QStringLiteral("修改备注"), QStringLiteral("备注："),
        QLineEdit::Normal, selectedNote());
    emit noteUpdateRequested(id, note);
}

void AlarmPage::onCloseClicked()
{
    const int id = selectedAlarmId();
    if (id < 0) {
        QMessageBox::information(this, QStringLiteral("提示"),
                                 QStringLiteral("请先选择一条告警"));
        return;
    }
    emit closeRequested(id);
}
