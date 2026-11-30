#include "devicemanagementpage.h"

#include "devicemodel.h"
#include "devicefilterproxymodel.h"

#include <QComboBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QTableView>
#include <QVBoxLayout>

DeviceManagementPage::DeviceManagementPage(QWidget *parent)
    : PageBase(QStringLiteral("设备管理"),
               QStringLiteral("宿舍用电设备列表；数据来自 TCP 遥测消息，使用 Model/View 组织。"),
               parent)
{
    auto *toolbar = new QHBoxLayout();
    toolbar->setSpacing(8);

    m_searchEdit = new QLineEdit(this);
    m_searchEdit->setPlaceholderText(QStringLiteral("搜索设备ID或房间…"));
    m_searchEdit->setClearButtonEnabled(true);
    m_searchEdit->setMaximumWidth(260);

    m_statusFilter = new QComboBox(this);
    m_statusFilter->addItem(QStringLiteral("全部状态"));
    m_statusFilter->addItem(QStringLiteral("在线"));
    m_statusFilter->addItem(QStringLiteral("离线"));

    m_countLabel = new QLabel(this);
    m_countLabel->setStyleSheet(QStringLiteral("color:#666666;"));

    toolbar->addWidget(m_searchEdit);
    toolbar->addWidget(m_statusFilter);
    toolbar->addStretch();
    toolbar->addWidget(m_countLabel);
    contentLayout()->addLayout(toolbar);

    m_model = new DeviceModel(this);
    m_proxy = new DeviceFilterProxyModel(this);
    m_proxy->setSourceModel(m_model);

    auto *table = new QTableView(this);
    table->setModel(m_proxy);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setAlternatingRowColors(true);
    table->setSortingEnabled(true);
    table->verticalHeader()->setVisible(false);
    table->horizontalHeader()->setStretchLastSection(true);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    contentLayout()->addWidget(table, 1);

    m_hintLabel = new QLabel(
        QStringLiteral("暂无设备数据：等待模拟器通过 TCP 接入并上报遥测。"),
        this);
    m_hintLabel->setStyleSheet(QStringLiteral("color:#999999;"));
    contentLayout()->addWidget(m_hintLabel);

    connect(m_searchEdit, &QLineEdit::textChanged,
            m_proxy, &DeviceFilterProxyModel::setSearchText);
    connect(m_statusFilter, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int index) {
                int filter = -1;
                if (index == 1)
                    filter = 1;
                else if (index == 2)
                    filter = 0;
                m_proxy->setOnlineFilter(filter);
            });
    connect(m_model, &QAbstractItemModel::rowsInserted,
            this, &DeviceManagementPage::updateDeviceCount);
    connect(m_model, &QAbstractItemModel::rowsRemoved,
            this, &DeviceManagementPage::updateDeviceCount);
    connect(m_model, &QAbstractItemModel::modelReset,
            this, &DeviceManagementPage::updateDeviceCount);

    updateDeviceCount();
}

void DeviceManagementPage::updateDeviceCount()
{
    const int count = m_model->rowCount();
    m_countLabel->setText(QStringLiteral("共 %1 台设备").arg(count));
    m_hintLabel->setVisible(count == 0);
}
