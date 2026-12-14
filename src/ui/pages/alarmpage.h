#ifndef ALARMPAGE_H
#define ALARMPAGE_H

#include <QVector>

#include "database/alarmrepository.h"
#include "pagebase.h"

class QComboBox;
class QLabel;
class QTableWidget;

// 告警中心：展示阈值告警，支持确认、备注与关闭。
class AlarmPage : public PageBase
{
    Q_OBJECT

public:
    explicit AlarmPage(QWidget *parent = nullptr);

    void setAlarms(const QVector<AlarmRecord> &alarms);

signals:
    void confirmRequested(int alarmId, const QString &note);
    void noteUpdateRequested(int alarmId, const QString &note);
    void closeRequested(int alarmId);

private slots:
    void onConfirmClicked();
    void onNoteClicked();
    void onCloseClicked();
    void applyFilter();

private:
    int selectedAlarmId() const;
    QString selectedNote() const;

    QVector<AlarmRecord> m_alarms;
    QComboBox *m_levelFilter = nullptr;
    QTableWidget *m_table = nullptr;
    QLabel *m_hintLabel = nullptr;
};

#endif // ALARMPAGE_H
