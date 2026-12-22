#ifndef LOGPAGE_H
#define LOGPAGE_H

#include <QStringList>

#include "pagebase.h"

class QLineEdit;
class QPlainTextEdit;

// 通信日志：原始报文与解析记录，支持关键字过滤。
class LogPage : public PageBase
{
    Q_OBJECT

public:
    explicit LogPage(QWidget *parent = nullptr);

    void appendLog(const QString &text);

private slots:
    void onFilterChanged(const QString &text);

private:
    void rebuildView();

    QLineEdit *m_filterEdit = nullptr;
    QPlainTextEdit *m_logEdit = nullptr;
    QStringList m_entries;
};

#endif // LOGPAGE_H
