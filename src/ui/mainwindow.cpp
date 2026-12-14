#include "mainwindow.h"
#include "ui_mainwindow.h"

#include "common/protocol.h"
#include "database/alarmrepository.h"
#include "database/commandrepository.h"
#include "database/databasemanager.h"
#include "database/devicerepository.h"
#include "database/logrepository.h"
#include "database/telemetryrepository.h"
#include "network/clientsession.h"
#include "network/tcpserver.h"
#include "pages/alarmpage.h"
#include "pages/devicemanagementpage.h"
#include "pages/historypage.h"
#include "pages/logpage.h"
#include "pages/overviewpage.h"
#include "pages/roomdetailpage.h"
#include "pages/settingspage.h"
#include "pages/trendpage.h"
#include "services/alarmservice.h"
#include "services/deviceservice.h"

#include <QDateTime>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QStackedWidget>
#include <QStatusBar>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    setupNavigation();
    setupDatabase();
    setupNetworking();
}

MainWindow::~MainWindow()
{
    delete m_logRepo;
    delete m_commandRepo;
    delete m_alarmRepo;
    delete m_telemetryRepo;
    delete m_deviceRepo;
    delete ui;
}

void MainWindow::setupNavigation()
{
    m_overviewPage = new OverviewPage(this);
    m_devicePage = new DeviceManagementPage(this);
    m_logPage = new LogPage(this);
    m_alarmPage = new AlarmPage(this);
    m_historyPage = new HistoryPage(this);

    ui->stackedWidget->addWidget(m_overviewPage);
    ui->stackedWidget->addWidget(m_devicePage);
    ui->stackedWidget->addWidget(new RoomDetailPage(this));
    ui->stackedWidget->addWidget(new TrendPage(this));
    ui->stackedWidget->addWidget(m_alarmPage);
    ui->stackedWidget->addWidget(m_historyPage);
    ui->stackedWidget->addWidget(m_logPage);
    ui->stackedWidget->addWidget(new SettingsPage(this));

    ui->navList->addItems({QStringLiteral("总览看板"),
                           QStringLiteral("设备管理"),
                           QStringLiteral("设备详情与处置"),
                           QStringLiteral("用电趋势"),
                           QStringLiteral("告警中心"),
                           QStringLiteral("历史查询与导出"),
                           QStringLiteral("通信日志"),
                           QStringLiteral("系统设置")});

    connect(ui->navList, &QListWidget::currentRowChanged,
            this, &MainWindow::onNavChanged);

    ui->navList->setCurrentRow(0);
    statusBar()->showMessage(QStringLiteral("就绪"));
}

void MainWindow::setupDatabase()
{
    m_db = new DatabaseManager(this);
    QString error;
    const QString path = DatabaseManager::defaultDatabasePath();
    if (!m_db->open(path, &error)) {
        const QString message = QStringLiteral("数据库打开失败：") + error;
        appendLog(message);
        QMessageBox::warning(this, QStringLiteral("数据库错误"),
                             message + QStringLiteral("\n历史数据与告警将不可用。"));
        return;
    }

    m_dbOk = true;
    m_deviceRepo = new DeviceRepository(m_db);
    m_telemetryRepo = new TelemetryRepository(m_db);
    m_alarmRepo = new AlarmRepository(m_db);
    m_commandRepo = new CommandRepository(m_db);
    m_logRepo = new LogRepository(m_db);
    appendLog(QStringLiteral("数据库已打开：") + path);
}

void MainWindow::setupNetworking()
{
    m_server = new TcpServer(this);
    m_service = new DeviceService(m_devicePage->deviceModel(), this);
    if (m_dbOk)
        m_service->setRepositories(m_deviceRepo, m_telemetryRepo);

    m_alarmService = new AlarmService(m_alarmRepo, this);

    connect(m_server, &TcpServer::messageReceived,
            m_service, &DeviceService::handleMessage);
    connect(m_server, &TcpServer::sessionClosed,
            m_service, &DeviceService::handleSessionClosed);
    connect(m_service, &DeviceService::telemetryUpdated,
            m_alarmService, &AlarmService::checkTelemetry);

    connect(m_server, &TcpServer::logMessage, this, [this](const QString &text) {
        appendLog(text);
    });
    connect(m_server, &TcpServer::listenFailed, this, [this](const QString &error) {
        appendLog(QStringLiteral("监听失败：") + error);
    });
    connect(m_server, &TcpServer::sessionOpened, this, [this](ClientSession *) {
        updateConnectionStatus();
    });
    connect(m_server, &TcpServer::sessionClosed, this, [this](ClientSession *) {
        updateConnectionStatus();
    });

    connect(m_service, &DeviceService::logMessage, this, [this](const QString &text) {
        appendLog(text);
    });
    connect(m_service, &DeviceService::statsChanged, this,
            [this](int online, int total, double totalEnergy) {
                if (m_overviewPage)
                    m_overviewPage->setDeviceStats(online, total, totalEnergy);
            });

    connect(m_alarmService, &AlarmService::logMessage, this, [this](const QString &text) {
        appendLog(text);
    });
    connect(m_alarmService, &AlarmService::alarmRaised, this, [this](const AlarmRecord &) {
        refreshAlarms();
        appendLog(QStringLiteral("告警已入库，告警中心已刷新"));
    });
    connect(m_alarmService, &AlarmService::alarmsChanged,
            this, &MainWindow::refreshAlarms);
    connect(m_alarmService, &AlarmService::alarmCountChanged, this, [this](int count) {
        if (m_overviewPage)
            m_overviewPage->setAlarmCount(count);
    });

    connect(m_alarmPage, &AlarmPage::confirmRequested, this,
            [this](int id, const QString &note) {
                if (m_alarmService)
                    m_alarmService->confirmAlarm(id, note);
            });
    connect(m_alarmPage, &AlarmPage::noteUpdateRequested, this,
            [this](int id, const QString &note) {
                if (m_alarmService)
                    m_alarmService->updateNote(id, note);
            });
    connect(m_alarmPage, &AlarmPage::closeRequested, this, [this](int id) {
        if (m_alarmService)
            m_alarmService->closeAlarm(id);
    });

    connect(m_historyPage, &HistoryPage::queryRequested, this,
            [this](const QString &room, const QDateTime &start, const QDateTime &end) {
                refreshHistory(room, start, end);
            });

    m_server->start(Protocol::kDefaultPort);
    updateConnectionStatus();
    restorePersistedState();
}

void MainWindow::restorePersistedState()
{
    if (!m_dbOk)
        return;

    QString error;
    QVector<DeviceInfo> devices = m_deviceRepo->loadDevices(&error);
    if (!error.isEmpty())
        appendLog(QStringLiteral("加载设备失败：") + error);

    double totalEnergy = 0.0;
    for (DeviceInfo &device : devices) {
        device.online = false;
        m_deviceRepo->upsertDevice(device);
        totalEnergy += device.energy;
    }
    m_devicePage->deviceModel()->setDevices(devices);

    if (m_historyPage)
        m_historyPage->setRooms(m_telemetryRepo->distinctRooms());

    refreshAlarms();

    if (m_overviewPage) {
        m_overviewPage->setDeviceStats(0, devices.size(), totalEnergy);
        m_overviewPage->setAlarmCount(m_alarmService->unconfirmedCount());
    }
    if (!devices.isEmpty())
        appendLog(QStringLiteral("已从数据库恢复 %1 台设备的历史信息").arg(devices.size()));
}

void MainWindow::refreshAlarms()
{
    if (!m_alarmPage || !m_alarmService)
        return;
    m_alarmPage->setAlarms(m_alarmService->alarms());
}

void MainWindow::refreshHistory(const QString &room, const QDateTime &start,
                                const QDateTime &end)
{
    if (!m_dbOk || !m_historyPage)
        return;

    QString error;
    const QVector<TelemetryRecord> records =
        m_telemetryRepo->query(room, start.toMSecsSinceEpoch(), end.toMSecsSinceEpoch(),
                               500, &error);
    if (!error.isEmpty()) {
        appendLog(QStringLiteral("历史查询失败：") + error);
        return;
    }
    m_historyPage->setHistory(records);
}

void MainWindow::appendLog(const QString &text)
{
    if (m_logPage)
        m_logPage->appendLog(text);
    if (m_logRepo)
        m_logRepo->insert(QDateTime::currentMSecsSinceEpoch(), QStringLiteral("sys"),
                          QString(), text);
    statusBar()->showMessage(text, 4000);
}

void MainWindow::onNavChanged(int row)
{
    if (row < 0 || row >= ui->stackedWidget->count())
        return;

    ui->stackedWidget->setCurrentIndex(row);

    QListWidgetItem *item = ui->navList->item(row);
    if (item) {
        ui->labelPageTitle->setText(item->text());
        statusBar()->showMessage(QStringLiteral("当前页面：") + item->text());
    }
}

void MainWindow::updateConnectionStatus()
{
    if (!m_server)
        return;

    const int count = m_server->sessions().size();
    if (m_server->isListening()) {
        ui->labelConnStatus->setText(
            QStringLiteral("● 监听 %1 · 设备 %2").arg(m_server->port()).arg(count));
        ui->labelConnStatus->setStyleSheet(
            QStringLiteral("color:#b9f6ca; font-size:12px;"));
    } else {
        ui->labelConnStatus->setText(QStringLiteral("● 未监听"));
        ui->labelConnStatus->setStyleSheet(
            QStringLiteral("color:#ffb4b4; font-size:12px;"));
    }
}
