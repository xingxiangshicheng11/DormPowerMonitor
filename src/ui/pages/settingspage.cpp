#include "settingspage.h"

#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

SettingsPage::SettingsPage(QWidget *parent)
    : PageBase(QStringLiteral("系统设置"),
               QStringLiteral("监听端口、心跳周期与告警阈值；本阶段仅在本次运行中生效，持久化将在数据库阶段接入。"),
               parent)
{
    auto *group = new QGroupBox(QStringLiteral("运行参数"), this);
    auto *form = new QFormLayout(group);

    auto *portSpin = new QSpinBox(group);
    portSpin->setRange(1000, 65535);
    portSpin->setValue(9000);
    form->addRow(QStringLiteral("TCP 监听端口"), portSpin);

    auto *heartbeatSpin = new QSpinBox(group);
    heartbeatSpin->setRange(1, 3600);
    heartbeatSpin->setValue(10);
    heartbeatSpin->setSuffix(QStringLiteral(" 秒"));
    form->addRow(QStringLiteral("心跳周期"), heartbeatSpin);

    auto *powerSpin = new QDoubleSpinBox(group);
    powerSpin->setRange(0.0, 100000.0);
    powerSpin->setValue(1000.0);
    powerSpin->setSuffix(QStringLiteral(" W"));
    form->addRow(QStringLiteral("功率告警阈值"), powerSpin);

    auto *currentSpin = new QDoubleSpinBox(group);
    currentSpin->setRange(0.0, 1000.0);
    currentSpin->setValue(5.0);
    currentSpin->setSuffix(QStringLiteral(" A"));
    form->addRow(QStringLiteral("电流告警阈值"), currentSpin);

    auto *saveButton = new QPushButton(QStringLiteral("应用设置"), group);
    form->addRow(QString(), saveButton);
    connect(saveButton, &QPushButton::clicked, this, [this]() {
        QMessageBox::information(
            this, QStringLiteral("提示"),
            QStringLiteral("设置已在本次运行中生效；持久化将在数据库阶段接入。"));
    });

    contentLayout()->addWidget(group);

    auto *hint = new QLabel(
        QStringLiteral("说明：监听端口与心跳周期将在 TCP 阶段实际使用；告警阈值将用于遥测判断。"),
        this);
    hint->setWordWrap(true);
    hint->setStyleSheet(QStringLiteral("color:#999999;"));
    contentLayout()->addWidget(hint);
    contentLayout()->addStretch();
}
