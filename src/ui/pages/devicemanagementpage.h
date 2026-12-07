#ifndef DEVICEMANAGEMENTPAGE_H
#define DEVICEMANAGEMENTPAGE_H

#include "pagebase.h"

class QComboBox;
class QLabel;
class QLineEdit;
class QTableView;
class DeviceModel;
class DeviceFilterProxyModel;

// 设备管理：设备列表（Model/View）、搜索与在线状态过滤
class DeviceManagementPage : public PageBase
{
    Q_OBJECT

public:
    explicit DeviceManagementPage(QWidget *parent = nullptr);

    DeviceModel *deviceModel() const { return m_model; }

private slots:
    void updateDeviceCount();

private:
    DeviceModel *m_model = nullptr;
    DeviceFilterProxyModel *m_proxy = nullptr;
    QLineEdit *m_searchEdit = nullptr;
    QComboBox *m_statusFilter = nullptr;
    QLabel *m_countLabel = nullptr;
    QLabel *m_hintLabel = nullptr;
};

#endif // DEVICEMANAGEMENTPAGE_H
