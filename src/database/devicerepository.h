#ifndef DEVICEREPOSITORY_H
#define DEVICEREPOSITORY_H

#include <QString>
#include <QVector>

#include "models/devicemodel.h"

class DatabaseManager;

class DeviceRepository
{
public:
    explicit DeviceRepository(DatabaseManager *db);

    bool upsertDevice(const DeviceInfo &device, QString *error = nullptr);
    QVector<DeviceInfo> loadDevices(QString *error = nullptr) const;

private:
    DatabaseManager *m_db = nullptr;
};

#endif // DEVICEREPOSITORY_H
