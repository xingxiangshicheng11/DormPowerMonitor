#ifndef PAGEBASE_H
#define PAGEBASE_H

#include <QWidget>

class QLabel;
class QVBoxLayout;

// 所有功能页的统一基类：标题 + 说明 + 内容区
class PageBase : public QWidget
{
    Q_OBJECT

public:
    explicit PageBase(const QString &title, const QString &subtitle, QWidget *parent = nullptr);

    QVBoxLayout *contentLayout() const { return m_contentLayout; }
    void setSubtitle(const QString &text);

private:
    QLabel *m_subtitleLabel = nullptr;
    QVBoxLayout *m_contentLayout = nullptr;
};

#endif // PAGEBASE_H
