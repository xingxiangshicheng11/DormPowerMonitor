#include "logpage.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

namespace {
const int kMaxLogEntries = 1000;
}

LogPage::LogPage(QWidget *parent)
    : PageBase(QStringLiteral("通信日志"),
               QStringLiteral("设备上行与命令下行的原始报文与解析日志；支持关键字过滤。"),
               parent)
{
    auto *toolbar = new QHBoxLayout();
    toolbar->setSpacing(8);

    m_filterEdit = new QLineEdit(this);
    m_filterEdit->setPlaceholderText(QStringLiteral("过滤关键字（设备ID/类型/内容）…"));
    m_filterEdit->setClearButtonEnabled(true);
    m_filterEdit->setMaximumWidth(280);

    auto *clearButton = new QPushButton(QStringLiteral("清空日志"), this);
    connect(clearButton, &QPushButton::clicked, this, [this]() {
        m_entries.clear();
        if (m_logEdit)
            m_logEdit->clear();
    });

    toolbar->addWidget(m_filterEdit);
    toolbar->addWidget(clearButton);
    toolbar->addStretch();
    contentLayout()->addLayout(toolbar);

    m_logEdit = new QPlainTextEdit(this);
    m_logEdit->setReadOnly(true);
    m_logEdit->setMaximumBlockCount(kMaxLogEntries);
    m_logEdit->setPlaceholderText(
        QStringLiteral("暂无通信日志：TCP 接入后，设备上报与命令下发将在此显示。"));
    contentLayout()->addWidget(m_logEdit, 1);

    auto *hint = new QLabel(
        QStringLiteral("日志包含连接、遥测、告警、命令与应答记录，便于排查协议问题。"), this);
    hint->setStyleSheet(QStringLiteral("color:#999999;"));
    contentLayout()->addWidget(hint);

    connect(m_filterEdit, &QLineEdit::textChanged, this, &LogPage::onFilterChanged);
}

void LogPage::appendLog(const QString &text)
{
    m_entries.append(text);
    if (m_entries.size() > kMaxLogEntries)
        m_entries.removeFirst();

    if (!m_logEdit)
        return;
    const QString filter = m_filterEdit ? m_filterEdit->text().trimmed() : QString();
    if (filter.isEmpty() || text.contains(filter, Qt::CaseInsensitive))
        m_logEdit->appendPlainText(text);
}

void LogPage::onFilterChanged(const QString &)
{
    rebuildView();
}

void LogPage::rebuildView()
{
    if (!m_logEdit)
        return;
    m_logEdit->clear();
    const QString filter = m_filterEdit ? m_filterEdit->text().trimmed() : QString();
    for (const QString &entry : m_entries) {
        if (filter.isEmpty() || entry.contains(filter, Qt::CaseInsensitive))
            m_logEdit->appendPlainText(entry);
    }
}
