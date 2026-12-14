#ifndef HISTORYPAGE_H
#define HISTORYPAGE_H

#include <QDateTime>
#include <QStringList>
#include <QVector>

#include "database/telemetryrepository.h"
#include "pagebase.h"

class QComboBox;
class QDateTimeEdit;
class QLabel;
class QPushButton;
class QTableWidget;

// 历史查询与导出：按房间与时间范围查询历史遥测。
class HistoryPage : public PageBase
{
    Q_OBJECT

public:
    explicit HistoryPage(QWidget *parent = nullptr);

    void setRooms(const QStringList &rooms);
    void setHistory(const QVector<TelemetryRecord> &records);

signals:
    void queryRequested(const QString &room, const QDateTime &start, const QDateTime &end);
    void exportCsvRequested();
    void exportJsonRequested();

private slots:
    void onQueryClicked();

private:
    QComboBox *m_roomFilter = nullptr;
    QDateTimeEdit *m_startEdit = nullptr;
    QDateTimeEdit *m_endEdit = nullptr;
    QPushButton *m_queryButton = nullptr;
    QPushButton *m_csvButton = nullptr;
    QPushButton *m_jsonButton = nullptr;
    QTableWidget *m_table = nullptr;
    QLabel *m_hintLabel = nullptr;
};

#endif // HISTORYPAGE_H
