#include "mainwindow.h"
#include "ui_mainwindow.h"

#include "common/protocol.h"
#include "database/alarmrepository.h"
#include "database/commandrepository.h"
#include "database/databasemanager.h"
#include "database/devicerepository.h"
#include "database/logrepository.h"
#include "database/telemetryrepository.h"
#include "export/exportservice.h"
#include "models/devicemodel.h"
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
#include "services/commandservice.h"
#include "services/deviceservice.h"
#include "services/statisticsservice.h"

#include <QDateTime>
#include <QFileDialog>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QStackedWidget>
#include <QStatusBar>
#include <QStringList>
#include <QTimer>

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
    m_roomDetailPage = new RoomDetailPage(this);
    m_trendPage = new TrendPage(this);
    m_logPage = new LogPage(this);
    m_alarmPage = new AlarmPage(this);
    m_historyPage = new HistoryPage(this);
    m_settingsPage = new SettingsPage(this);

    ui->stackedWidget->addWidget(m_overviewPage);
    ui->stackedWidget->addWidget(m_devicePage);
    ui->stackedWidget->addWidget(m_roomDetailPage);
    ui->stackedWidget->addWidget(m_trendPage);
    ui->stackedWidget->addWidget(m_alarmPage);
    ui->stackedWidget->addWidget(m_historyPage);
    ui->stackedWidget->addWidget(m_logPage);
    ui->stackedWidget->addWidget(m_settingsPage);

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
    m_commandService = new CommandService(m_server, m_commandRepo, this);
    m_statisticsService = new StatisticsService(m_telemetryRepo, this);

    const AppSettings settings = m_config.load();
    m_alarmService->setThresholds(settings.powerLimitW, settings.currentLimitA);
    m_service->setOfflineTimeoutMs(settings.offlineTimeoutSec * 1000);
    if (m_settingsPage) {
        m_settingsPage->setValues(settings.listenPort, settings.offlineTimeoutSec,
                                  settings.powerLimitW, settings.currentLimitA);
        connect(m_settingsPage, &SettingsPage::applyRequested, this,
                [this](int port, int timeoutSec, double power, double current) {
                    AppSettings updated;
                    updated.listenPort = port;
                    updated.offlineTimeoutSec = timeoutSec;
                    updated.powerLimitW = power;
                    updated.currentLimitA = current;
                    QString error;
                    if (!m_config.save(updated, &error)) {
                        QMessageBox::warning(this, QStringLiteral("保存设置失败"), error);
                        return;
                    }
                    m_alarmService->setThresholds(power, current);
                    m_service->setOfflineTimeoutMs(timeoutSec * 1000);
                    if (!m_server->isListening()
                        || m_server->port() != static_cast<quint16>(port)) {
                        m_server->stop();
                        if (!m_server->start(static_cast<quint16>(port))) {
                            QMessageBox::warning(
                                this, QStringLiteral("监听失败"),
                                QStringLiteral("无法监听端口 %1，请检查端口是否被占用。").arg(port));
                        }
                        updateConnectionStatus();
                    }
                    appendLog(QStringLiteral(
                        "设置已保存并生效：端口=%1 离线超时=%2s 功率阈值=%3W 电流阈值=%4A")
                        .arg(port).arg(timeoutSec).arg(power, 0, 'f', 1).arg(current, 0, 'f', 1));
                    QMessageBox::information(this, QStringLiteral("设置"),
                                             QStringLiteral("设置已保存并生效。"));
                });
    }

    connect(m_server, &TcpServer::messageReceived,
            m_service, &DeviceService::handleMessage);
    connect(m_server, &TcpServer::sessionClosed,
            m_service, &DeviceService::handleSessionClosed);
    connect(m_service, &DeviceService::telemetryUpdated,
            m_alarmService, &AlarmService::checkTelemetry);
    connect(m_service, &DeviceService::ackReceived,
            m_commandService, &CommandService::handleAck);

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
    connect(m_service, &DeviceService::telemetryUpdated, this, [this](const DeviceInfo &info) {
        if (m_roomDetailPage && m_roomDetailPage->currentDeviceId() == info.deviceId)
            m_roomDetailPage->showDeviceInfo(info);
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

    // 命令下发与 ACK
    connect(m_commandService, &CommandService::logMessage, this, [this](const QString &text) {
        appendLog(text);
    });
    connect(m_commandService, &CommandService::commandResult, this,
            [this](const QString &deviceId, int seq, const QString &status,
                   const QString &message) {
                if (m_roomDetailPage) {
                    m_roomDetailPage->appendCommandResult(
                        QStringLiteral("seq=%1 设备=%2 状态=%3 %4")
                            .arg(seq).arg(deviceId, status, message));
                }
                statusBar()->showMessage(QStringLiteral("命令 %1：%2").arg(seq).arg(status), 4000);
            });
    connect(m_roomDetailPage, &RoomDetailPage::commandRequested, this,
            [this](const QString &deviceId, const QString &command, const QJsonObject &params) {
                if (m_commandService && !m_commandService->sendCommand(deviceId, command, params))
                    appendLog(QStringLiteral("命令发送失败：") + command);
            });
    connect(m_roomDetailPage, &RoomDetailPage::deviceSelectionChanged, this,
            [this](const QString &deviceId) {
                const QVector<DeviceInfo> devices = m_devicePage->deviceModel()->devices();
                for (const DeviceInfo &device : devices) {
                    if (device.deviceId == deviceId) {
                        m_roomDetailPage->showDeviceInfo(device);
                        break;
                    }
                }
            });

    // 趋势曲线
    connect(m_trendPage, &TrendPage::trendQueryRequested, this,
            [this](const QString &deviceId, int metric, int windowMinutes) {
                if (!m_dbOk || !m_telemetryRepo)
                    return;
                const QDateTime end = QDateTime::currentDateTime();
                const QDateTime start = end.addSecs(-windowMinutes * 60);
                QString error;
                const QVector<TelemetryRecord> all = m_telemetryRepo->query(
                    QString(), start.toMSecsSinceEpoch(), end.toMSecsSinceEpoch(),
                    1000, &error);
                if (!error.isEmpty()) {
                    appendLog(QStringLiteral("趋势查询失败：") + error);
                    return;
                }
                QVector<TelemetryRecord> filtered;
                for (const TelemetryRecord &record : all) {
                    if (record.deviceId == deviceId)
                        filtered.append(record);
                }
                m_trendPage->setSeriesData(metric, filtered);
            });
    connect(m_trendPage, &TrendPage::timeOfUseQueryRequested, this, [this]() {
        if (!m_statisticsService || !m_trendPage)
            return;
        const QDateTime end = QDateTime::currentDateTime();
        const QDateTime start = end.addSecs(-24 * 3600);
        QString error;
        const QVector<TimeOfUseStat> stats =
            m_statisticsService->timeOfUseStats(start, end, &error);
        if (!error.isEmpty()) {
            appendLog(QStringLiteral("分时统计查询失败：") + error);
            return;
        }
        m_trendPage->setTimeOfUseStats(stats);
    });

    // 历史查询与导出
    connect(m_historyPage, &HistoryPage::queryRequested, this,
            [this](const QString &room, const QDateTime &start, const QDateTime &end) {
                refreshHistory(room, start, end);
            });
    connect(m_historyPage, &HistoryPage::exportCsvRequested, this, [this]() {
        exportHistory(true);
    });
    connect(m_historyPage, &HistoryPage::exportJsonRequested, this, [this]() {
        exportHistory(false);
    });

    // 设备下拉联动
    DeviceModel *model = m_devicePage->deviceModel();
    connect(model, &QAbstractItemModel::rowsInserted, this,
            [this](const QModelIndex &, int, int) { updateDeviceSelectors(); });
    connect(model, &QAbstractItemModel::rowsRemoved, this,
            [this](const QModelIndex &, int, int) { updateDeviceSelectors(); });
    connect(model, &QAbstractItemModel::modelReset, this,
            &MainWindow::updateDeviceSelectors);

    // 排行定时刷新
    m_rankTimer = new QTimer(this);
    m_rankTimer->setInterval(5000);
    connect(m_rankTimer, &QTimer::timeout, this, &MainWindow::refreshRanking);
    m_rankTimer->start();

    m_server->start(static_cast<quint16>(settings.listenPort));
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
    updateDeviceSelectors();
    refreshRanking();

    if (m_overviewPage) {
        m_overviewPage->setDeviceStats(0, devices.size(), totalEnergy);
        m_overviewPage->setAlarmCount(m_alarmService->unconfirmedCount());
    }
    if (!devices.isEmpty())
        appendLog(QStringLiteral("已从数据库恢复 %1 台设备的历史信息").arg(devices.size()));
}

void MainWindow::updateDeviceSelectors()
{
    if (!m_devicePage)
        return;

    QStringList ids;
    const QVector<DeviceInfo> devices = m_devicePage->deviceModel()->devices();
    for (const DeviceInfo &device : devices)
        ids.append(device.deviceId);

    if (m_trendPage)
        m_trendPage->setDevices(ids);
    if (m_roomDetailPage)
        m_roomDetailPage->setDevices(ids);
}

void MainWindow::refreshAlarms()
{
    if (!m_alarmService)
        return;
    const QVector<AlarmRecord> alarms = m_alarmService->alarms();
    if (m_alarmPage)
        m_alarmPage->setAlarms(alarms);
    if (m_overviewPage)
        m_overviewPage->setAlarms(alarms);
}

void MainWindow::refreshRanking()
{
    if (!m_dbOk || !m_telemetryRepo || !m_overviewPage)
        return;
    const QDateTime end = QDateTime::currentDateTime();
    const QDateTime start = end.addSecs(-24 * 3600);
    QString error;
    const QVector<RoomRankRecord> ranking =
        m_telemetryRepo->roomRanking(start.toMSecsSinceEpoch(),
                                     end.toMSecsSinceEpoch(), 5, &error);
    if (error.isEmpty())
        m_overviewPage->setRanking(ranking);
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
    m_lastHistoryRecords = records;
    m_historyPage->setHistory(records);
}

void MainWindow::exportHistory(bool csv)
{
    if (m_lastHistoryRecords.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("提示"),
                                 QStringLiteral("请先查询历史数据再导出。"));
        return;
    }

    const QString stamp = QDateTime::currentDateTime()
                              .toString(QStringLiteral("yyyyMMdd_HHmmss"));
    const QString defaultName =
        QStringLiteral("telemetry_%1.%2")
            .arg(stamp, csv ? QStringLiteral("csv") : QStringLiteral("json"));
    const QString filter = csv ? QStringLiteral("CSV 文件 (*.csv)")
                               : QStringLiteral("JSON 文件 (*.json)");
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出历史遥测"), defaultName, filter);
    if (path.isEmpty())
        return;

    QString error;
    const bool ok = csv ? ExportService::exportCsv(path, m_lastHistoryRecords, &error)
                        : ExportService::exportJson(path, m_lastHistoryRecords, &error);
    if (ok) {
        appendLog(QStringLiteral("历史数据已导出：") + path);
        QMessageBox::information(this, QStringLiteral("导出成功"),
                                 QStringLiteral("已导出到：\n") + path);
    } else {
        appendLog(QStringLiteral("导出失败：") + error);
        QMessageBox::warning(this, QStringLiteral("导出失败"), error);
    }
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
            QStringLiteral("● 监听 %1 · 连接 %2").arg(m_server->port()).arg(count));
        ui->labelConnStatus->setStyleSheet(
            QStringLiteral("color:#b9f6ca; font-size:12px;"));
    } else {
        ui->labelConnStatus->setText(QStringLiteral("● 未监听"));
        ui->labelConnStatus->setStyleSheet(
            QStringLiteral("color:#ffb4b4; font-size:12px;"));
    }
}
