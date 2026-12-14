#include "trendpage.h"

#include <QComboBox>
#include <QDateTime>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTimer>
#include <QVBoxLayout>

namespace {

double metricValue(const TelemetryRecord &record, int metric)
{
    switch (metric) {
    case 0:
        return record.voltage;
    case 1:
        return record.current;
    case 2:
        return record.power;
    case 3:
    default:
        return record.energy;
    }
}

QString metricName(int metric)
{
    switch (metric) {
    case 0:
        return QStringLiteral("电压 (V)");
    case 1:
        return QStringLiteral("电流 (A)");
    case 2:
        return QStringLiteral("功率 (W)");
    case 3:
    default:
        return QStringLiteral("电量 (kWh)");
    }
}

} // namespace

TrendPage::TrendPage(QWidget *parent)
    : PageBase(QStringLiteral("用电趋势"),
               QStringLiteral("电压、电流、功率与用电量曲线，数据来自 SQLite 中的历史遥测。"),
               parent)
{
    auto *toolbar = new QHBoxLayout();
    toolbar->setSpacing(8);

    toolbar->addWidget(new QLabel(QStringLiteral("设备"), this));
    m_deviceCombo = new QComboBox(this);
    m_deviceCombo->setMinimumWidth(130);
    toolbar->addWidget(m_deviceCombo);

    toolbar->addWidget(new QLabel(QStringLiteral("指标"), this));
    m_metricCombo = new QComboBox(this);
    m_metricCombo->addItems({QStringLiteral("电压 (V)"), QStringLiteral("电流 (A)"),
                             QStringLiteral("功率 (W)"), QStringLiteral("电量 (kWh)")});
    toolbar->addWidget(m_metricCombo);

    toolbar->addWidget(new QLabel(QStringLiteral("范围"), this));
    m_windowCombo = new QComboBox(this);
    m_windowCombo->addItem(QStringLiteral("最近 10 分钟"), 10);
    m_windowCombo->addItem(QStringLiteral("最近 30 分钟"), 30);
    m_windowCombo->addItem(QStringLiteral("最近 1 小时"), 60);
    toolbar->addWidget(m_windowCombo);

    auto *refreshButton = new QPushButton(QStringLiteral("刷新曲线"), this);
    toolbar->addWidget(refreshButton);
    toolbar->addStretch();
    contentLayout()->addLayout(toolbar);

    m_chart = new QChart();
    m_chart->setTitle(QStringLiteral("用电趋势"));
    m_chart->legend()->hide();

    m_series = new QLineSeries();
    m_chart->addSeries(m_series);

    m_axisX = new QDateTimeAxis();
    m_axisX->setFormat(QStringLiteral("HH:mm:ss"));
    m_axisX->setTitleText(QStringLiteral("时间"));
    m_axisX->setTickCount(6);

    m_axisY = new QValueAxis();
    m_axisY->setTitleText(QStringLiteral("数值"));
    m_axisY->setLabelFormat(QStringLiteral("%.2f"));

    m_chart->addAxis(m_axisX, Qt::AlignBottom);
    m_chart->addAxis(m_axisY, Qt::AlignLeft);
    m_series->attachAxis(m_axisX);
    m_series->attachAxis(m_axisY);

    const QDateTime now = QDateTime::currentDateTime();
    m_axisX->setRange(now.addSecs(-600), now);
    m_axisY->setRange(0.0, 1.0);

    m_chartView = new QChartView(m_chart, this);
    m_chartView->setRenderHint(QPainter::Antialiasing);
    contentLayout()->addWidget(m_chartView, 1);

    m_hintLabel = new QLabel(
        QStringLiteral("接入设备并产生历史数据后，点击\"刷新曲线\"查看趋势。"), this);
    m_hintLabel->setStyleSheet(QStringLiteral("color:#999999;"));
    contentLayout()->addWidget(m_hintLabel);

    auto *touGroup = new QGroupBox(
        QStringLiteral("分时用电统计（峰 / 平 / 谷，最近 24 小时）"), this);
    auto *touLayout = new QVBoxLayout(touGroup);
    m_touTable = new QTableWidget(0, 5, touGroup);
    m_touTable->setHorizontalHeaderLabels({QStringLiteral("时段"),
                                           QStringLiteral("采样数"),
                                           QStringLiteral("平均功率(W)"),
                                           QStringLiteral("最大功率(W)"),
                                           QStringLiteral("估算电量(kWh)")});
    m_touTable->verticalHeader()->setVisible(false);
    m_touTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_touTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_touTable->setSelectionMode(QAbstractItemView::NoSelection);
    m_touTable->setMaximumHeight(150);
    touLayout->addWidget(m_touTable);
    contentLayout()->addWidget(touGroup);

    connect(refreshButton, &QPushButton::clicked, this, &TrendPage::requestRefresh);
    connect(m_metricCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int) { requestRefresh(); });

    m_refreshTimer = new QTimer(this);
    m_refreshTimer->setInterval(3000);
    connect(m_refreshTimer, &QTimer::timeout, this, [this]() {
        if (isVisible())
            requestRefresh();
    });
    m_refreshTimer->start();
}

void TrendPage::setDevices(const QStringList &deviceIds)
{
    const QString current = m_deviceCombo->currentText();
    m_deviceCombo->blockSignals(true);
    m_deviceCombo->clear();
    m_deviceCombo->addItems(deviceIds);
    const int index = m_deviceCombo->findText(current);
    if (index >= 0)
        m_deviceCombo->setCurrentIndex(index);
    m_deviceCombo->blockSignals(false);
}

void TrendPage::requestRefresh()
{
    if (m_deviceCombo->count() == 0) {
        m_hintLabel->setText(QStringLiteral("暂无设备：等待模拟器接入。"));
        return;
    }
    const int windowMinutes = m_windowCombo->currentData().toInt();
    emit trendQueryRequested(m_deviceCombo->currentText(),
                             m_metricCombo->currentIndex(), windowMinutes);
    emit timeOfUseQueryRequested();
}

void TrendPage::setTimeOfUseStats(const QVector<TimeOfUseStat> &stats)
{
    if (!m_touTable)
        return;

    m_touTable->setRowCount(0);
    for (const TimeOfUseStat &stat : stats) {
        const int row = m_touTable->rowCount();
        m_touTable->insertRow(row);
        m_touTable->setItem(row, 0, new QTableWidgetItem(stat.period));
        m_touTable->setItem(row, 1, new QTableWidgetItem(QString::number(stat.samples)));
        m_touTable->setItem(row, 2, new QTableWidgetItem(QString::number(stat.avgPower, 'f', 1)));
        m_touTable->setItem(row, 3, new QTableWidgetItem(QString::number(stat.maxPower, 'f', 1)));
        m_touTable->setItem(row, 4, new QTableWidgetItem(QString::number(stat.energy, 'f', 3)));
    }
}

void TrendPage::setSeriesData(int metric, const QVector<TelemetryRecord> &records)
{
    m_series->clear();
    m_chart->setTitle(QStringLiteral("用电趋势 - %1").arg(metricName(metric)));

    if (records.isEmpty()) {
        const QDateTime now = QDateTime::currentDateTime();
        m_axisX->setRange(now.addSecs(-600), now);
        m_axisY->setRange(0.0, 1.0);
        m_hintLabel->setText(QStringLiteral("该时间范围内暂无历史数据。"));
        return;
    }

    qint64 minTs = records.first().ts;
    qint64 maxTs = records.first().ts;
    double minValue = metricValue(records.first(), metric);
    double maxValue = minValue;

    // 查询结果按时间倒序，反转后按时间正序绘制
    for (int i = records.size() - 1; i >= 0; --i) {
        const TelemetryRecord &record = records.at(i);
        const double value = metricValue(record, metric);
        m_series->append(static_cast<qreal>(record.ts), value);
        if (record.ts < minTs)
            minTs = record.ts;
        if (record.ts > maxTs)
            maxTs = record.ts;
        if (value < minValue)
            minValue = value;
        if (value > maxValue)
            maxValue = value;
    }

    if (maxTs == minTs)
        maxTs = minTs + 1000;
    m_axisX->setRange(QDateTime::fromMSecsSinceEpoch(minTs),
                      QDateTime::fromMSecsSinceEpoch(maxTs));

    double padding = (maxValue - minValue) * 0.1;
    if (padding <= 0.0)
        padding = 1.0;
    m_axisY->setRange(minValue - padding, maxValue + padding);

    m_hintLabel->setText(QStringLiteral("共 %1 个数据点").arg(records.size()));
}
