#include "mainwindow.h"
#include "ui_mainwindow.h"

#include "pages/alarmpage.h"
#include "pages/devicemanagementpage.h"
#include "pages/historypage.h"
#include "pages/logpage.h"
#include "pages/overviewpage.h"
#include "pages/roomdetailpage.h"
#include "pages/settingspage.h"
#include "pages/trendpage.h"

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
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::setupNavigation()
{
    ui->stackedWidget->addWidget(new OverviewPage(this));
    ui->stackedWidget->addWidget(new DeviceManagementPage(this));
    ui->stackedWidget->addWidget(new RoomDetailPage(this));
    ui->stackedWidget->addWidget(new TrendPage(this));
    ui->stackedWidget->addWidget(new AlarmPage(this));
    ui->stackedWidget->addWidget(new HistoryPage(this));
    ui->stackedWidget->addWidget(new LogPage(this));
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
