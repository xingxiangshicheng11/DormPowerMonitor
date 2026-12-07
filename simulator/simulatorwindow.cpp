#include "simulatorwindow.h"

#include "common/protocol.h"
#include "tcpclient.h"

#include <QAbstractItemView>
#include <QBrush>
#include <QColor>
#include <QDateTime>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QStatusBar>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>

SimulatorWindow::SimulatorWindow(QWidget *parent)
    : QMainWindow(parent)
{
    buildUi();
    initDevices();

    m_client = new TcpClient(this);
    connect(m_client, &TcpClient::connected, this, &SimulatorWindow::onClientConnected);
    connect(m_client, &TcpClient::disconnected, this, &SimulatorWindow::onClientDisconnected);
    connect(m_client, &TcpClient::messageReceived, this, &SimulatorWindow::onClientMessage);
    connect(m_client, &TcpClient::logMessage, this, &SimulatorWindow::appendLog);

    m_telemetryTimer = new QTimer(this);
    connect(m_telemetryTimer, &QTimer::timeout, this, &SimulatorWindow::onTelemetryTick);

    m_heartbeatTimer = new QTimer(this);
    m_heartbeatTimer->setInterval(Protocol::kHeartbeatIntervalMs);
    connect(m_heartbeatTimer, &QTimer::timeout, this, &SimulatorWindow::onHeartbeatTick);

    connect(m_connectButton, &QPushButton::clicked, this, &SimulatorWindow::onConnectClicked);
    connect(m_toggleButton, &QPushButton::clicked, this, &SimulatorWindow::onToggleSelected);
    connect(m_allOnlineButton, &QPushButton::clicked, this, &SimulatorWindow::onAllOnline);
    connect(m_intervalSpin, QOverload<int>::of(&QSpinBox::valueChanged),
            this, [this](int value) { m_telemetryTimer->setInterval(value); });

    appendLog(QStringLiteral("模拟器启动，12 个虚拟设备就绪"));
}

SimulatorWindow::~SimulatorWindow() = default;

void SimulatorWindow::buildUi()
{
    setWindowTitle(QStringLiteral("智慧宿舍用电节点模拟器"));
    resize(920, 660);

    auto *central = new QWidget(this);
    setCentralWidget(central);
    auto *root = new QVBoxLayout(central);
    root->setContentsMargins(12, 12, 12, 12);
    root->setSpacing(8);

    auto *connGroup = new QGroupBox(QStringLiteral("连接"), central);
    auto *connLayout = new QHBoxLayout(connGroup);
    connLayout->addWidget(new QLabel(QStringLiteral("主机"), connGroup));
    m_hostEdit = new QLineEdit(QString::fromLatin1(Protocol::kDefaultHost), connGroup);
    m_hostEdit->setMaximumWidth(150);
    connLayout->addWidget(m_hostEdit);
    connLayout->addWidget(new QLabel(QStringLiteral("端口"), connGroup));
    m_portSpin = new QSpinBox(connGroup);
    m_portSpin->setRange(1, 65535);
    m_portSpin->setValue(Protocol::kDefaultPort);
    connLayout->addWidget(m_portSpin);
    m_connectButton = new QPushButton(QStringLiteral("连接"), connGroup);
    connLayout->addWidget(m_connectButton);
    m_statusLabel = new QLabel(QStringLiteral("未连接"), connGroup);
    m_statusLabel->setStyleSheet(QStringLiteral("color:#c62828;"));
    connLayout->addWidget(m_statusLabel);
    connLayout->addStretch();
    root->addWidget(connGroup);

    auto *runGroup = new QGroupBox(QStringLiteral("运行控制"), central);
    auto *runLayout = new QHBoxLayout(runGroup);
    runLayout->addWidget(new QLabel(QStringLiteral("上报周期(ms)"), runGroup));
    m_intervalSpin = new QSpinBox(runGroup);
    m_intervalSpin->setRange(500, 10000);
    m_intervalSpin->setSingleStep(500);
    m_intervalSpin->setValue(Protocol::kDefaultTelemetryIntervalMs);
    runLayout->addWidget(m_intervalSpin);
    m_toggleButton = new QPushButton(QStringLiteral("切换选中设备在线/离线"), runGroup);
    runLayout->addWidget(m_toggleButton);
    m_allOnlineButton = new QPushButton(QStringLiteral("全部恢复在线"), runGroup);
    runLayout->addWidget(m_allOnlineButton);
    runLayout->addStretch();
    root->addWidget(runGroup);

    m_table = new QTableWidget(0, 7, central);
    m_table->setHorizontalHeaderLabels({QStringLiteral("设备ID"),
                                        QStringLiteral("房间"),
                                        QStringLiteral("在线"),
                                        QStringLiteral("电压(V)"),
                                        QStringLiteral("电流(A)"),
                                        QStringLiteral("功率(W)"),
                                        QStringLiteral("电量(kWh)")});
    m_table->verticalHeader()->setVisible(false);
    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setAlternatingRowColors(true);
    root->addWidget(m_table, 1);

    auto *logGroup = new QGroupBox(QStringLiteral("运行日志"), central);
    auto *logLayout = new QVBoxLayout(logGroup);
    m_log = new QPlainTextEdit(logGroup);
    m_log->setReadOnly(true);
    logLayout->addWidget(m_log);
    root->addWidget(logGroup, 1);

    statusBar()->showMessage(QStringLiteral("就绪"));
}

void SimulatorWindow::initDevices()
{
    m_devices.clear();
    for (int i = 0; i < 12; ++i) {
        const QString id = QStringLiteral("A%1").arg(101 + i);
        m_devices.append(VirtualDevice(id, id, 0.4 + i * 0.12));
    }

    m_table->setRowCount(m_devices.size());
    for (int row = 0; row < m_devices.size(); ++row) {
        m_table->setItem(row, 0, new QTableWidgetItem(m_devices.at(row).deviceId()));
        m_table->setItem(row, 1, new QTableWidgetItem(m_devices.at(row).room()));
        m_table->setItem(row, 2, new QTableWidgetItem(QStringLiteral("在线")));
        for (int col = 3; col < 7; ++col)
            m_table->setItem(row, col, new QTableWidgetItem(QStringLiteral("—")));
    }
    refreshAllRows();
}

void SimulatorWindow::onConnectClicked()
{
    if (m_connected) {
        m_client->stop();
        return;
    }
    m_statusLabel->setText(QStringLiteral("连接中…"));
    m_statusLabel->setStyleSheet(QStringLiteral("color:#ef6c00;"));
    m_client->start(m_hostEdit->text().trimmed(), static_cast<quint16>(m_portSpin->value()));
}

void SimulatorWindow::onClientConnected()
{
    m_connected = true;
    m_statusLabel->setText(QStringLiteral("已连接"));
    m_statusLabel->setStyleSheet(QStringLiteral("color:#2e7d32;"));
    m_connectButton->setText(QStringLiteral("断开"));

    m_telemetryTimer->setInterval(m_intervalSpin->value());
    m_telemetryTimer->start();
    m_heartbeatTimer->start();
    sendRegisterAll();
    appendLog(QStringLiteral("开始注册设备并按周期上报遥测"));
}

void SimulatorWindow::onClientDisconnected()
{
    m_connected = false;
    m_statusLabel->setText(QStringLiteral("未连接"));
    m_statusLabel->setStyleSheet(QStringLiteral("color:#c62828;"));
    m_connectButton->setText(QStringLiteral("连接"));
    m_telemetryTimer->stop();
    m_heartbeatTimer->stop();
    appendLog(QStringLiteral("连接已断开，等待重连…"));
}

void SimulatorWindow::onTelemetryTick()
{
    const double seconds = m_intervalSpin->value() / 1000.0;
    for (int row = 0; row < m_devices.size(); ++row) {
        VirtualDevice &device = m_devices[row];
        if (!device.isOnline()) {
            refreshRow(row);
            continue;
        }
        device.step(seconds);
        if (m_client->isConnected())
            m_client->sendMessage(device.telemetryMessage());
        refreshRow(row);
    }
}

void SimulatorWindow::onHeartbeatTick()
{
    if (!m_client->isConnected())
        return;
    for (int row = 0; row < m_devices.size(); ++row) {
        VirtualDevice &device = m_devices[row];
        if (device.isOnline())
            m_client->sendMessage(device.heartbeatMessage());
    }
}

void SimulatorWindow::onClientMessage(const QJsonObject &message)
{
    const QString type = message.value(QString::fromLatin1(Protocol::Field::MsgType)).toString();
    if (type != QString::fromLatin1(Protocol::MsgType::Command))
        return;

    const QString deviceId = message.value(QString::fromLatin1(Protocol::Field::DeviceId)).toString();
    const int seq = message.value(QString::fromLatin1(Protocol::Field::Seq)).toInt();
    const QString command = message.value(QString::fromLatin1(Protocol::Field::Command)).toString();

    appendLog(QStringLiteral("收到命令 %1 → %2 (seq=%3)").arg(deviceId, command).arg(seq));
    sendAck(deviceId, seq, QStringLiteral("ok"));
}

void SimulatorWindow::sendAck(const QString &deviceId, int seq, const QString &result)
{
    if (!m_client->isConnected())
        return;

    QJsonObject payload;
    payload[QString::fromLatin1(Protocol::Field::Result)] = result;
    payload[QString::fromLatin1(Protocol::Field::Error)] = QString();

    QJsonObject ack;
    ack[QString::fromLatin1(Protocol::Field::DeviceId)] = deviceId;
    ack[QString::fromLatin1(Protocol::Field::MsgType)] =
        QString::fromLatin1(Protocol::MsgType::Ack);
    ack[QString::fromLatin1(Protocol::Field::Timestamp)] =
        static_cast<double>(QDateTime::currentMSecsSinceEpoch());
    ack[QString::fromLatin1(Protocol::Field::Seq)] = seq;
    ack[QString::fromLatin1(Protocol::Field::Payload)] = payload;

    m_client->sendMessage(ack);
    appendLog(QStringLiteral("发送 ACK：%1 seq=%2 %3").arg(deviceId).arg(seq).arg(result));
}

void SimulatorWindow::onToggleSelected()
{
    const int row = m_table->currentRow();
    if (row < 0 || row >= m_devices.size()) {
        appendLog(QStringLiteral("请先在表格中选择一个设备"));
        return;
    }
    VirtualDevice &device = m_devices[row];
    device.setOnline(!device.isOnline());
    refreshRow(row);
    appendLog(QStringLiteral("%1 切换为 %2").arg(
        device.deviceId(),
        device.isOnline() ? QStringLiteral("在线") : QStringLiteral("离线")));
}

void SimulatorWindow::onAllOnline()
{
    for (VirtualDevice &device : m_devices)
        device.setOnline(true);
    refreshAllRows();
    appendLog(QStringLiteral("全部设备恢复在线"));
}

void SimulatorWindow::refreshRow(int row)
{
    if (row < 0 || row >= m_devices.size())
        return;
    const VirtualDevice &device = m_devices.at(row);

    m_table->item(row, 2)->setText(device.isOnline() ? QStringLiteral("在线")
                                                     : QStringLiteral("离线"));
    m_table->item(row, 2)->setForeground(
        QBrush(QColor(device.isOnline() ? QStringLiteral("#2e7d32")
                                        : QStringLiteral("#c62828"))));
    m_table->item(row, 3)->setText(QString::number(device.voltage(), 'f', 1));
    m_table->item(row, 4)->setText(QString::number(device.current(), 'f', 2));
    m_table->item(row, 5)->setText(QString::number(device.power(), 'f', 1));
    m_table->item(row, 6)->setText(QString::number(device.energy(), 'f', 3));
}

void SimulatorWindow::refreshAllRows()
{
    for (int row = 0; row < m_devices.size(); ++row)
        refreshRow(row);
}

void SimulatorWindow::sendRegisterAll()
{
    if (!m_client->isConnected())
        return;
    for (VirtualDevice &device : m_devices) {
        if (device.isOnline())
            m_client->sendMessage(device.registerMessage());
    }
}

void SimulatorWindow::appendLog(const QString &text)
{
    if (!m_log)
        return;
    m_log->appendPlainText(QStringLiteral("[%1] %2")
                               .arg(QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss")),
                                    text));
}
