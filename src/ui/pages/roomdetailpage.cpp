#include "roomdetailpage.h"

#include <QComboBox>
#include <QDateTime>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

namespace {

QLabel *makeValueLabel(QWidget *parent)
{
    auto *label = new QLabel(QStringLiteral("—"), parent);
    label->setStyleSheet(QStringLiteral("color:#333333;"));
    return label;
}

} // namespace

RoomDetailPage::RoomDetailPage(QWidget *parent)
    : PageBase(QStringLiteral("设备详情与处置"),
               QStringLiteral("查看单个设备的实时参数并下发处置命令（经 TCP 下发，设备返回 ACK）。"),
               parent)
{
    auto *selector = new QHBoxLayout();
    selector->setSpacing(8);
    selector->addWidget(new QLabel(QStringLiteral("设备"), this));
    m_deviceCombo = new QComboBox(this);
    m_deviceCombo->setMinimumWidth(160);
    selector->addWidget(m_deviceCombo);
    selector->addStretch();
    contentLayout()->addLayout(selector);

    auto *columns = new QHBoxLayout();
    columns->setSpacing(16);

    auto *infoGroup = new QGroupBox(QStringLiteral("设备信息"), this);
    auto *infoForm = new QFormLayout(infoGroup);
    m_deviceIdLabel = makeValueLabel(infoGroup);
    m_roomLabel = makeValueLabel(infoGroup);
    m_statusLabel = makeValueLabel(infoGroup);
    m_voltageLabel = makeValueLabel(infoGroup);
    m_currentLabel = makeValueLabel(infoGroup);
    m_powerLabel = makeValueLabel(infoGroup);
    m_energyLabel = makeValueLabel(infoGroup);
    m_lastSeenLabel = makeValueLabel(infoGroup);
    infoForm->addRow(QStringLiteral("设备ID"), m_deviceIdLabel);
    infoForm->addRow(QStringLiteral("房间"), m_roomLabel);
    infoForm->addRow(QStringLiteral("在线状态"), m_statusLabel);
    infoForm->addRow(QStringLiteral("电压 (V)"), m_voltageLabel);
    infoForm->addRow(QStringLiteral("电流 (A)"), m_currentLabel);
    infoForm->addRow(QStringLiteral("功率 (W)"), m_powerLabel);
    infoForm->addRow(QStringLiteral("累计电量 (kWh)"), m_energyLabel);
    infoForm->addRow(QStringLiteral("最近通信"), m_lastSeenLabel);
    columns->addWidget(infoGroup, 1);

    auto *commandGroup = new QGroupBox(QStringLiteral("处置命令"), this);
    auto *commandLayout = new QVBoxLayout(commandGroup);
    auto *commandHint = new QLabel(
        QStringLiteral("命令经 TCP 下发，模拟器返回 ACK；下方显示匹配结果与超时状态。"),
        commandGroup);
    commandHint->setWordWrap(true);
    commandHint->setStyleSheet(QStringLiteral("color:#666666;"));
    commandLayout->addWidget(commandHint);

    auto *statusButton = new QPushButton(QStringLiteral("获取状态 (get_status)"), commandGroup);
    auto *limitButton = new QPushButton(QStringLiteral("远程限电 (set_limit)"), commandGroup);
    auto *resetButton = new QPushButton(QStringLiteral("复位 (reset)"), commandGroup);
    commandLayout->addWidget(statusButton);
    commandLayout->addWidget(limitButton);
    commandLayout->addWidget(resetButton);
    commandLayout->addStretch();
    columns->addWidget(commandGroup, 1);

    contentLayout()->addLayout(columns, 1);

    auto *replyGroup = new QGroupBox(QStringLiteral("命令结果与应答"), this);
    auto *replyLayout = new QVBoxLayout(replyGroup);
    m_replyEdit = new QPlainTextEdit(replyGroup);
    m_replyEdit->setReadOnly(true);
    m_replyEdit->setMaximumBlockCount(200);
    m_replyEdit->setPlaceholderText(QStringLiteral("暂无应答记录"));
    replyLayout->addWidget(m_replyEdit);
    contentLayout()->addWidget(replyGroup, 1);

    connect(m_deviceCombo, &QComboBox::currentTextChanged,
            this, [this](const QString &deviceId) {
                if (!deviceId.isEmpty())
                    emit deviceSelectionChanged(deviceId);
            });
    connect(statusButton, &QPushButton::clicked, this, &RoomDetailPage::onGetStatus);
    connect(limitButton, &QPushButton::clicked, this, &RoomDetailPage::onSetLimit);
    connect(resetButton, &QPushButton::clicked, this, &RoomDetailPage::onReset);
}

void RoomDetailPage::setDevices(const QStringList &deviceIds)
{
    const QString current = m_deviceCombo->currentText();
    m_deviceCombo->blockSignals(true);
    m_deviceCombo->clear();
    m_deviceCombo->addItems(deviceIds);
    const int index = m_deviceCombo->findText(current);
    if (index >= 0)
        m_deviceCombo->setCurrentIndex(index);
    m_deviceCombo->blockSignals(false);

    if (m_deviceCombo->count() > 0)
        emit deviceSelectionChanged(m_deviceCombo->currentText());
}

QString RoomDetailPage::currentDeviceId() const
{
    return m_deviceCombo->currentText();
}

void RoomDetailPage::showDeviceInfo(const DeviceInfo &info)
{
    m_deviceIdLabel->setText(info.deviceId);
    m_roomLabel->setText(info.room);
    m_statusLabel->setText(info.online ? QStringLiteral("在线") : QStringLiteral("离线"));
    m_statusLabel->setStyleSheet(info.online
                                     ? QStringLiteral("color:#2e7d32;")
                                     : QStringLiteral("color:#c62828;"));
    m_voltageLabel->setText(QString::number(info.voltage, 'f', 1));
    m_currentLabel->setText(QString::number(info.current, 'f', 2));
    m_powerLabel->setText(QString::number(info.power, 'f', 1));
    m_energyLabel->setText(QString::number(info.energy, 'f', 3));
    m_lastSeenLabel->setText(info.lastSeen.isValid()
                                 ? info.lastSeen.toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"))
                                 : QStringLiteral("—"));
}

void RoomDetailPage::appendCommandResult(const QString &text)
{
    if (m_replyEdit)
        m_replyEdit->appendPlainText(
            QStringLiteral("[%1] %2")
                .arg(QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss")), text));
}

void RoomDetailPage::onGetStatus()
{
    const QString deviceId = currentDeviceId();
    if (deviceId.isEmpty())
        return;
    emit commandRequested(deviceId, QStringLiteral("get_status"), QJsonObject());
}

void RoomDetailPage::onSetLimit()
{
    const QString deviceId = currentDeviceId();
    if (deviceId.isEmpty())
        return;
    QJsonObject params;
    params[QStringLiteral("power_limit")] = 0.0;
    emit commandRequested(deviceId, QStringLiteral("set_limit"), params);
}

void RoomDetailPage::onReset()
{
    const QString deviceId = currentDeviceId();
    if (deviceId.isEmpty())
        return;
    emit commandRequested(deviceId, QStringLiteral("reset"), QJsonObject());
}
