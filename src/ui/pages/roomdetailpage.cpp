#include "roomdetailpage.h"

#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

namespace {

QLabel *makeValueLabel(const QString &text, QWidget *parent)
{
    auto *label = new QLabel(text, parent);
    label->setStyleSheet(QStringLiteral("color:#333333;"));
    return label;
}

} // namespace

RoomDetailPage::RoomDetailPage(QWidget *parent)
    : PageBase(QStringLiteral("设备详情与处置"),
               QStringLiteral("查看单个设备的实时参数并下发处置命令（TCP 通信接入后可用）。"),
               parent)
{
    auto *columns = new QHBoxLayout();
    columns->setSpacing(16);

    auto *infoGroup = new QGroupBox(QStringLiteral("设备信息"), this);
    auto *infoForm = new QFormLayout(infoGroup);
    infoForm->addRow(QStringLiteral("设备ID"), makeValueLabel(QStringLiteral("—"), infoGroup));
    infoForm->addRow(QStringLiteral("房间"), makeValueLabel(QStringLiteral("—"), infoGroup));
    infoForm->addRow(QStringLiteral("在线状态"), makeValueLabel(QStringLiteral("—"), infoGroup));
    infoForm->addRow(QStringLiteral("电压 (V)"), makeValueLabel(QStringLiteral("—"), infoGroup));
    infoForm->addRow(QStringLiteral("电流 (A)"), makeValueLabel(QStringLiteral("—"), infoGroup));
    infoForm->addRow(QStringLiteral("功率 (W)"), makeValueLabel(QStringLiteral("—"), infoGroup));
    infoForm->addRow(QStringLiteral("累计电量 (kWh)"), makeValueLabel(QStringLiteral("—"), infoGroup));
    infoForm->addRow(QStringLiteral("最近通信"), makeValueLabel(QStringLiteral("—"), infoGroup));
    columns->addWidget(infoGroup, 1);

    auto *commandGroup = new QGroupBox(QStringLiteral("处置命令"), this);
    auto *commandLayout = new QVBoxLayout(commandGroup);
    auto *commandHint = new QLabel(
        QStringLiteral("命令需经 TCP 下发并由设备返回 ACK；通信接入后启用。"), commandGroup);
    commandHint->setWordWrap(true);
    commandHint->setStyleSheet(QStringLiteral("color:#666666;"));
    commandLayout->addWidget(commandHint);

    const QString tooltip = QStringLiteral("待 TCP 通信接入后启用");
    auto *statusButton = new QPushButton(QStringLiteral("获取状态"), commandGroup);
    auto *limitButton = new QPushButton(QStringLiteral("远程限电"), commandGroup);
    auto *resetButton = new QPushButton(QStringLiteral("复位"), commandGroup);
    for (QPushButton *button : {statusButton, limitButton, resetButton}) {
        button->setEnabled(false);
        button->setToolTip(tooltip);
        commandLayout->addWidget(button);
    }
    commandLayout->addStretch();

    auto *resultLabel = new QLabel(QStringLiteral("命令结果将在此显示"), commandGroup);
    resultLabel->setStyleSheet(QStringLiteral("color:#999999;"));
    commandLayout->addWidget(resultLabel);
    columns->addWidget(commandGroup, 1);

    contentLayout()->addLayout(columns, 1);

    auto *replyGroup = new QGroupBox(QStringLiteral("最近应答"), this);
    auto *replyLayout = new QVBoxLayout(replyGroup);
    auto *replyEdit = new QPlainTextEdit(replyGroup);
    replyEdit->setReadOnly(true);
    replyEdit->setPlaceholderText(QStringLiteral("暂无应答记录"));
    replyLayout->addWidget(replyEdit);
    contentLayout()->addWidget(replyGroup, 1);
}
