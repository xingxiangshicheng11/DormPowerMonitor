#ifndef LOGPAGE_H
#define LOGPAGE_H

#include "pagebase.h"

class QPlainTextEdit;

// 通信日志（原始报文与解析结果）
class LogPage : public PageBase
{
    Q_OBJECT

public:
    explicit LogPage(QWidget *parent = nullptr);

    void appendLog(const QString &text);

private:
    QPlainTextEdit *m_logEdit = nullptr;
};

#endif // LOGPAGE_H
