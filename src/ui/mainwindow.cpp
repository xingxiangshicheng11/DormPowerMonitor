#include "mainwindow.h"
#include "ui_mainwindow.h"

#include "common/protocol.h"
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
#include "services/deviceservice.h"

#include <QLabel>
#include <QListWidget>
#include <QStackedWidget>
#include <QStatusBar>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    setupNavigation();
    setupNetworking();
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::setupNavigation()
{
    m_overviewPage = new OverviewPage(this);
    m_devicePage = new DeviceManagementPage(this);
    m_logPage = new LogPage(this);

    ui->stackedWidget->addWidget(m_overviewPage);
    ui->stackedWidget->addWidget(m_devicePage);
    ui->stackedWidget->addWidget(new RoomDetailPage(this));
    ui->stackedWidget->addWidget(new TrendPage(this));
    ui->stackedWidget->addWidget(new AlarmPage(this));
    ui->stackedWidget->addWidget(new HistoryPage(this));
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

void MainWindow::setupNetworking()
{
    m_server = new TcpServer(this);
    m_service = new DeviceService(m_devicePage->deviceModel(), this);

    connect(m_server, &TcpServer::messageReceived,
            m_service, &DeviceService::handleMessage);
    connect(m_server, &TcpServer::sessionClosed,
            m_service, &DeviceService::handleSessionClosed);

    connect(m_server, &TcpServer::logMessage, this, [this](const QString &text) {
        if (m_logPage)
            m_logPage->appendLog(text);
        statusBar()->showMessage(text, 4000);
    });
    connect(m_server, &TcpServer::listenFailed, this, [this](const QString &error) {
        const QString text = QStringLiteral("监听失败：") + error;
        if (m_logPage)
            m_logPage->appendLog(text);
        statusBar()->showMessage(text, 8000);
    });
    connect(m_server, &TcpServer::sessionOpened, this, [this](ClientSession *) {
        updateConnectionStatus();
    });
    connect(m_server, &TcpServer::sessionClosed, this, [this](ClientSession *) {
        updateConnectionStatus();
    });

    connect(m_service, &DeviceService::logMessage, this, [this](const QString &text) {
        if (m_logPage)
            m_logPage->appendLog(text);
    });
    connect(m_service, &DeviceService::statsChanged, this, [this](int online, int total) {
        if (m_overviewPage)
            m_overviewPage->setDeviceStats(online, total);
    });

    m_server->start(Protocol::kDefaultPort);
    updateConnectionStatus();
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
