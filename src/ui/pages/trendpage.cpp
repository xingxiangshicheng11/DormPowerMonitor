#include "trendpage.h"

#include <QFont>
#include <QFrame>
#include <QLabel>
#include <QVBoxLayout>

TrendPage::TrendPage(QWidget *parent)
    : PageBase(QStringLiteral("用电趋势"),
               QStringLiteral("电压、电流、功率与用电量曲线，基于历史遥测数据生成。"),
               parent)
{
    auto *chartFrame = new QFrame(this);
    chartFrame->setObjectName(QStringLiteral("chartFrame"));
    chartFrame->setStyleSheet(QStringLiteral(
        "QFrame#chartFrame { background-color:#fafbfd; border:1px dashed #c9d3e3;"
        " border-radius:8px; }"));

    auto *layout = new QVBoxLayout(chartFrame);
    layout->setContentsMargins(24, 24, 24, 24);
    layout->addStretch();

    auto *title = new QLabel(QStringLiteral("趋势曲线区域"), chartFrame);
    QFont titleFont = title->font();
    titleFont.setPointSize(titleFont.pointSize() + 4);
    titleFont.setBold(true);
    title->setFont(titleFont);
    title->setAlignment(Qt::AlignCenter);
    layout->addWidget(title);

    auto *hint = new QLabel(
        QStringLiteral("接入 Qt Charts 与真实遥测数据后，将在此绘制电压 / 电流 / 功率 / 电量曲线。"),
        chartFrame);
    hint->setAlignment(Qt::AlignCenter);
    hint->setWordWrap(true);
    hint->setStyleSheet(QStringLiteral("color:#888888;"));
    layout->addWidget(hint);
    layout->addStretch();

    contentLayout()->addWidget(chartFrame, 1);
}
