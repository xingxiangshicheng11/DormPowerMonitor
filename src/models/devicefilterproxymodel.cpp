#include "devicefilterproxymodel.h"
#include "devicemodel.h"

DeviceFilterProxyModel::DeviceFilterProxyModel(QObject *parent)
    : QSortFilterProxyModel(parent)
{
    setDynamicSortFilter(true);
}

void DeviceFilterProxyModel::setSearchText(const QString &text)
{
    m_search = text.trimmed();
    invalidateFilter();
}

void DeviceFilterProxyModel::setOnlineFilter(int filter)
{
    m_onlineFilter = filter;
    invalidateFilter();
}

bool DeviceFilterProxyModel::filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const
{
    Q_UNUSED(sourceParent);

    auto *model = qobject_cast<DeviceModel *>(sourceModel());
    if (!model)
        return true;

    const DeviceInfo &d = model->deviceAt(sourceRow);

    if (!m_search.isEmpty()) {
        const bool idMatch = d.deviceId.contains(m_search, Qt::CaseInsensitive);
        const bool roomMatch = d.room.contains(m_search, Qt::CaseInsensitive);
        if (!idMatch && !roomMatch)
            return false;
    }

    if (m_onlineFilter == 1 && !d.online)
        return false;
    if (m_onlineFilter == 0 && d.online)
        return false;

    return true;
}
