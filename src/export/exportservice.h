#ifndef EXPORTSERVICE_H
#define EXPORTSERVICE_H

#include <QString>
#include <QVector>

#include "database/telemetryrepository.h"

// 遥测历史数据导出：CSV / JSON。
class ExportService
{
public:
    static bool exportCsv(const QString &filePath,
                          const QVector<TelemetryRecord> &records,
                          QString *error = nullptr);

    static bool exportJson(const QString &filePath,
                           const QVector<TelemetryRecord> &records,
                           QString *error = nullptr);
};

#endif // EXPORTSERVICE_H
