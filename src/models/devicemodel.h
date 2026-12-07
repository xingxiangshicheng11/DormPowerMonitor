#ifndef DEVICEMODEL_H
#define DEVICEMODEL_H

#include <QAbstractTableModel>
#include <QDateTime>
#include <QString>
#include <QVector>

// 单个设备的运行时信息（后续由 TCP 遥测消息填充）
struct DeviceInfo
{
    QString deviceId;
    QString room;
    bool online = false;
    double voltage = 0.0;
    double current = 0.0;
    double power = 0.0;
    double energy = 0.0;
    QDateTime lastSeen;
};

class DeviceModel : public QAbstractTableModel
{
    Q_OBJECT

public:
    enum Column {
        ColDeviceId = 0,
        ColRoom,
        ColOnline,
        ColVoltage,
        ColCurrent,
        ColPower,
        ColEnergy,
        ColLastSeen,
        ColumnCount
    };

    explicit DeviceModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation,
                        int role = Qt::DisplayRole) const override;

    const DeviceInfo &deviceAt(int row) const;
    QVector<DeviceInfo> devices() const { return m_devices; }

    void setDevices(const QVector<DeviceInfo> &devices);
    void upsertDevice(const DeviceInfo &device);
    void clear();

private:
    int indexOf(const QString &deviceId) const;

    QVector<DeviceInfo> m_devices;
};

#endif // DEVICEMODEL_H
