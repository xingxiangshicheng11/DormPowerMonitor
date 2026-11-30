#ifndef HISTORYPAGE_H
#define HISTORYPAGE_H

#include "pagebase.h"

// 历史查询与导出（数据接入后填充）
class HistoryPage : public PageBase
{
    Q_OBJECT

public:
    explicit HistoryPage(QWidget *parent = nullptr);
};

#endif // HISTORYPAGE_H
