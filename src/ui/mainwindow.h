#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QVector>

#include "common/appconfig.h"
#include "database/telemetryrepository.h"

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class QDateTime;
class QTimer;
class TcpServer;
class DeviceService;
class AlarmService;
class CommandService;
class StatisticsService;
class OverviewPage;
class DeviceManagementPage;
class RoomDetailPage;
class TrendPage;
class LogPage;
class AlarmPage;
class HistoryPage;
class SettingsPage;
class DatabaseManager;
class DeviceRepository;
class TelemetryRepository;
class AlarmRepository;
class CommandRepository;
class LogRepository;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    void onNavChanged(int row);
    void updateConnectionStatus();

private:
    void setupNavigation();
    void setupDatabase();
    void setupNetworking();
    void restorePersistedState();
    void updateDeviceSelectors();
    void refreshAlarms();
    void refreshRanking();
    void refreshHistory(const QString &room, const QDateTime &start, const QDateTime &end);
    void exportHistory(bool csv);
    void appendLog(const QString &text);

    Ui::MainWindow *ui;
    TcpServer *m_server = nullptr;
    DeviceService *m_service = nullptr;
    AlarmService *m_alarmService = nullptr;
    CommandService *m_commandService = nullptr;
    StatisticsService *m_statisticsService = nullptr;
    OverviewPage *m_overviewPage = nullptr;
    DeviceManagementPage *m_devicePage = nullptr;
    RoomDetailPage *m_roomDetailPage = nullptr;
    TrendPage *m_trendPage = nullptr;
    LogPage *m_logPage = nullptr;
    AlarmPage *m_alarmPage = nullptr;
    HistoryPage *m_historyPage = nullptr;
    SettingsPage *m_settingsPage = nullptr;

    AppConfig m_config;

    DatabaseManager *m_db = nullptr;
    DeviceRepository *m_deviceRepo = nullptr;
    TelemetryRepository *m_telemetryRepo = nullptr;
    AlarmRepository *m_alarmRepo = nullptr;
    CommandRepository *m_commandRepo = nullptr;
    LogRepository *m_logRepo = nullptr;
    bool m_dbOk = false;

    QTimer *m_rankTimer = nullptr;
    QVector<TelemetryRecord> m_lastHistoryRecords;
};

#endif // MAINWINDOW_H
