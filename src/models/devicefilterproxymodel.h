#ifndef DEVICEFILTERPROXYMODEL_H
#define DEVICEFILTERPROXYMODEL_H

#include <QSortFilterProxyModel>

// 设备列表的搜索与在线状态过滤
class DeviceFilterProxyModel : public QSortFilterProxyModel
{
    Q_OBJECT

public:
    explicit DeviceFilterProxyModel(QObject *parent = nullptr);

    void setSearchText(const QString &text);
    void setOnlineFilter(int filter); // -1 全部, 1 在线, 0 离线

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;

private:
    QString m_search;
    int m_onlineFilter = -1;
};

#endif // DEVICEFILTERPROXYMODEL_H
