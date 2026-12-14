#ifndef TRENDPAGE_H
#define TRENDPAGE_H

#include <QStringList>
#include <QVector>

#include "database/telemetryrepository.h"
#include "pagebase.h"

#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QtCharts/QDateTimeAxis>
#include <QtCharts/QLineSeries>
#include <QtCharts/QValueAxis>

QT_CHARTS_USE_NAMESPACE

class QComboBox;
class QLabel;
class QTimer;

// 用电趋势：基于数据库历史遥测，使用 Qt Charts 绘制曲线。
class TrendPage : public PageBase
{
    Q_OBJECT

public:
    explicit TrendPage(QWidget *parent = nullptr);

    void setDevices(const QStringList &deviceIds);
    void setSeriesData(int metric, const QVector<TelemetryRecord> &records);

signals:
    void trendQueryRequested(const QString &deviceId, int metric, int windowMinutes);

private slots:
    void requestRefresh();

private:
    QComboBox *m_deviceCombo = nullptr;
    QComboBox *m_metricCombo = nullptr;
    QComboBox *m_windowCombo = nullptr;
    QLabel *m_hintLabel = nullptr;
    QTimer *m_refreshTimer = nullptr;

    QChart *m_chart = nullptr;
    QChartView *m_chartView = nullptr;
    QLineSeries *m_series = nullptr;
    QDateTimeAxis *m_axisX = nullptr;
    QValueAxis *m_axisY = nullptr;
};

#endif // TRENDPAGE_H
