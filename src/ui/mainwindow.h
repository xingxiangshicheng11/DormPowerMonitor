#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class QDateTime;
class TcpServer;
class DeviceService;
class AlarmService;
class OverviewPage;
class DeviceManagementPage;
class LogPage;
class AlarmPage;
class HistoryPage;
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
    void refreshAlarms();
    void refreshHistory(const QString &room, const QDateTime &start, const QDateTime &end);
    void appendLog(const QString &text);

    Ui::MainWindow *ui;
    TcpServer *m_server = nullptr;
    DeviceService *m_service = nullptr;
    AlarmService *m_alarmService = nullptr;
    OverviewPage *m_overviewPage = nullptr;
    DeviceManagementPage *m_devicePage = nullptr;
    LogPage *m_logPage = nullptr;
    AlarmPage *m_alarmPage = nullptr;
    HistoryPage *m_historyPage = nullptr;

    DatabaseManager *m_db = nullptr;
    DeviceRepository *m_deviceRepo = nullptr;
    TelemetryRepository *m_telemetryRepo = nullptr;
    AlarmRepository *m_alarmRepo = nullptr;
    CommandRepository *m_commandRepo = nullptr;
    LogRepository *m_logRepo = nullptr;
    bool m_dbOk = false;
};

#endif // MAINWINDOW_H
