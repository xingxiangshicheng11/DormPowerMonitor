#include "settingspage.h"

#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QLabel>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

SettingsPage::SettingsPage(QWidget *parent)
    : PageBase(QStringLiteral("系统设置"),
               QStringLiteral("监听端口、离线超时与告警阈值；保存后写入配置文件并立即生效。"),
               parent)
{
    auto *group = new QGroupBox(QStringLiteral("运行参数"), this);
    auto *form = new QFormLayout(group);

    m_portSpin = new QSpinBox(group);
    m_portSpin->setRange(1000, 65535);
    m_portSpin->setValue(9000);
    form->addRow(QStringLiteral("TCP 监听端口"), m_portSpin);

    m_timeoutSpin = new QSpinBox(group);
    m_timeoutSpin->setRange(1, 3600);
    m_timeoutSpin->setValue(15);
    m_timeoutSpin->setSuffix(QStringLiteral(" 秒"));
    form->addRow(QStringLiteral("离线超时"), m_timeoutSpin);

    m_powerSpin = new QDoubleSpinBox(group);
    m_powerSpin->setRange(0.0, 100000.0);
    m_powerSpin->setDecimals(1);
    m_powerSpin->setValue(1000.0);
    m_powerSpin->setSuffix(QStringLiteral(" W"));
    form->addRow(QStringLiteral("功率告警阈值"), m_powerSpin);

    m_currentSpin = new QDoubleSpinBox(group);
    m_currentSpin->setRange(0.0, 1000.0);
    m_currentSpin->setDecimals(2);
    m_currentSpin->setValue(5.0);
    m_currentSpin->setSuffix(QStringLiteral(" A"));
    form->addRow(QStringLiteral("电流告警阈值"), m_currentSpin);

    auto *saveButton = new QPushButton(QStringLiteral("应用并保存设置"), group);
    form->addRow(QString(), saveButton);
    contentLayout()->addWidget(group);

    auto *hint = new QLabel(
        QStringLiteral("说明：配置保存在用户目录的 config.ini；监听端口变更会重启监听，"
                       "告警阈值立即用于遥测判断，离线超时用于心跳判定。"),
        this);
    hint->setWordWrap(true);
    hint->setStyleSheet(QStringLiteral("color:#999999;"));
    contentLayout()->addWidget(hint);
    contentLayout()->addStretch();

    connect(saveButton, &QPushButton::clicked, this, &SettingsPage::onApplyClicked);
}

void SettingsPage::setValues(int listenPort, int offlineTimeoutSec,
                             double powerLimitW, double currentLimitA)
{
    m_portSpin->setValue(listenPort);
    m_timeoutSpin->setValue(offlineTimeoutSec);
    m_powerSpin->setValue(powerLimitW);
    m_currentSpin->setValue(currentLimitA);
}

void SettingsPage::onApplyClicked()
{
    emit applyRequested(m_portSpin->value(), m_timeoutSpin->value(),
                        m_powerSpin->value(), m_currentSpin->value());
}
