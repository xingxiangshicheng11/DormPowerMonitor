#include "pagebase.h"

#include <QFont>
#include <QLabel>
#include <QVBoxLayout>

PageBase::PageBase(const QString &title, const QString &subtitle, QWidget *parent)
    : QWidget(parent)
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(20, 16, 20, 16);
    root->setSpacing(8);

    auto *titleLabel = new QLabel(title, this);
    QFont titleFont = titleLabel->font();
    titleFont.setPointSize(titleFont.pointSize() + 6);
    titleFont.setBold(true);
    titleLabel->setFont(titleFont);
    root->addWidget(titleLabel);

    m_subtitleLabel = new QLabel(subtitle, this);
    m_subtitleLabel->setStyleSheet(QStringLiteral("color:#666666;"));
    m_subtitleLabel->setWordWrap(true);
    root->addWidget(m_subtitleLabel);

    m_contentLayout = new QVBoxLayout();
    m_contentLayout->setSpacing(10);
    root->addLayout(m_contentLayout, 1);
}

void PageBase::setSubtitle(const QString &text)
{
    if (m_subtitleLabel)
        m_subtitleLabel->setText(text);
}
