#include "logpage.h"

#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

LogPage::LogPage(QWidget *parent)
    : PageBase(QStringLiteral("通信日志"),
               QStringLiteral("设备上行与命令下行的原始报文与解析日志。"),
               parent)
{
    auto *toolbar = new QHBoxLayout();
    toolbar->setSpacing(8);

    auto *directionFilter = new QComboBox(this);
    directionFilter->addItem(QStringLiteral("全部方向"));
    directionFilter->addItem(QStringLiteral("上行"));
    directionFilter->addItem(QStringLiteral("下行"));
    directionFilter->setEnabled(false);
    directionFilter->setToolTip(QStringLiteral("待通信接入后启用"));

    auto *clearButton = new QPushButton(QStringLiteral("清空日志"), this);
    connect(clearButton, &QPushButton::clicked, this, [this]() {
        if (m_logEdit)
            m_logEdit->clear();
    });

    toolbar->addWidget(directionFilter);
    toolbar->addWidget(clearButton);
    toolbar->addStretch();
    contentLayout()->addLayout(toolbar);

    m_logEdit = new QPlainTextEdit(this);
    m_logEdit->setReadOnly(true);
    m_logEdit->setMaximumBlockCount(800);
    m_logEdit->setPlaceholderText(
        QStringLiteral("暂无通信日志：TCP 接入后，设备上报与命令下发将在此显示。"));
    contentLayout()->addWidget(m_logEdit, 1);

    auto *hint = new QLabel(
        QStringLiteral("日志包含原始 JSON 与解析字段，便于排查协议问题。"), this);
    hint->setStyleSheet(QStringLiteral("color:#999999;"));
    contentLayout()->addWidget(hint);
}

void LogPage::appendLog(const QString &text)
{
    if (m_logEdit)
        m_logEdit->appendPlainText(text);
}
