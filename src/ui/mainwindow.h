#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class TcpServer;
class DeviceService;
class OverviewPage;
class DeviceManagementPage;
class LogPage;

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
    void setupNetworking();

    Ui::MainWindow *ui;
    TcpServer *m_server = nullptr;
    DeviceService *m_service = nullptr;
    OverviewPage *m_overviewPage = nullptr;
    DeviceManagementPage *m_devicePage = nullptr;
    LogPage *m_logPage = nullptr;
};

#endif // MAINWINDOW_H
