#include "devicemodel.h"

#include <QColor>

DeviceModel::DeviceModel(QObject *parent)
    : QAbstractTableModel(parent)
{
}

int DeviceModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid())
        return 0;
    return m_devices.size();
}

int DeviceModel::columnCount(const QModelIndex &parent) const
{
    if (parent.isValid())
        return 0;
    return ColumnCount;
}

QVariant DeviceModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_devices.size())
        return QVariant();

    const DeviceInfo &d = m_devices.at(index.row());

    if (role == Qt::TextAlignmentRole)
        return QVariant(Qt::AlignCenter);

    if (role == Qt::ForegroundRole && index.column() == ColOnline)
        return QVariant(QColor(d.online ? QStringLiteral("#2e7d32")
                                        : QStringLiteral("#c62828")));

    if (role != Qt::DisplayRole)
        return QVariant();

    switch (index.column()) {
    case ColDeviceId:
        return d.deviceId;
    case ColRoom:
        return d.room;
    case ColOnline:
        return d.online ? QStringLiteral("在线") : QStringLiteral("离线");
    case ColVoltage:
        return QString::number(d.voltage, 'f', 1);
    case ColCurrent:
        return QString::number(d.current, 'f', 2);
    case ColPower:
        return QString::number(d.power, 'f', 1);
    case ColEnergy:
        return QString::number(d.energy, 'f', 2);
    case ColLastSeen:
        return d.lastSeen.isValid()
                   ? d.lastSeen.toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"))
                   : QStringLiteral("—");
    default:
        return QVariant();
    }
}

QVariant DeviceModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (role != Qt::DisplayRole)
        return QVariant();

    if (orientation == Qt::Vertical)
        return section + 1;

    switch (section) {
    case ColDeviceId:
        return QStringLiteral("设备ID");
    case ColRoom:
        return QStringLiteral("房间");
    case ColOnline:
        return QStringLiteral("在线状态");
    case ColVoltage:
        return QStringLiteral("电压(V)");
    case ColCurrent:
        return QStringLiteral("电流(A)");
    case ColPower:
        return QStringLiteral("功率(W)");
    case ColEnergy:
        return QStringLiteral("用电量(kWh)");
    case ColLastSeen:
        return QStringLiteral("最近通信");
    default:
        return QVariant();
    }
}

const DeviceInfo &DeviceModel::deviceAt(int row) const
{
    if (row >= 0 && row < m_devices.size())
        return m_devices.at(row);
    static const DeviceInfo empty;
    return empty;
}

void DeviceModel::setDevices(const QVector<DeviceInfo> &devices)
{
    beginResetModel();
    m_devices = devices;
    endResetModel();
}

void DeviceModel::upsertDevice(const DeviceInfo &device)
{
    const int row = indexOf(device.deviceId);
    if (row >= 0) {
        m_devices[row] = device;
        emit dataChanged(index(row, 0), index(row, ColumnCount - 1));
        return;
    }

    beginInsertRows(QModelIndex(), m_devices.size(), m_devices.size());
    m_devices.append(device);
    endInsertRows();
}

void DeviceModel::clear()
{
    beginResetModel();
    m_devices.clear();
    endResetModel();
}

int DeviceModel::indexOf(const QString &deviceId) const
{
    for (int i = 0; i < m_devices.size(); ++i) {
        if (m_devices.at(i).deviceId == deviceId)
            return i;
    }
    return -1;
}
