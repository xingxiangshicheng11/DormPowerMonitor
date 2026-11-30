#ifndef TRENDPAGE_H
#define TRENDPAGE_H

#include "pagebase.h"

// 用电趋势（Qt Charts 占位，数据接入后绘制）
class TrendPage : public PageBase
{
    Q_OBJECT

public:
    explicit TrendPage(QWidget *parent = nullptr);
};

#endif // TRENDPAGE_H
