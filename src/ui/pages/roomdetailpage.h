#ifndef ROOMDETAILPAGE_H
#define ROOMDETAILPAGE_H

#include "pagebase.h"

// 单设备详情与处置命令
class RoomDetailPage : public PageBase
{
    Q_OBJECT

public:
    explicit RoomDetailPage(QWidget *parent = nullptr);
};

#endif // ROOMDETAILPAGE_H
