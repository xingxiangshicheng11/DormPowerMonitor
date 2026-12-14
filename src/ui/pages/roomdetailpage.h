#ifndef ROOMDETAILPAGE_H
#define ROOMDETAILPAGE_H

#include <QJsonObject>
#include <QString>
#include <QStringList>

#include "models/devicemodel.h"
#include "pagebase.h"

class QComboBox;
class QLabel;
class QPlainTextEdit;

// 设备详情与处置命令：查看单个设备实时参数并下发控制命令。
class RoomDetailPage : public PageBase
{
    Q_OBJECT

public:
    explicit RoomDetailPage(QWidget *parent = nullptr);

    void setDevices(const QStringList &deviceIds);
    void showDeviceInfo(const DeviceInfo &info);
    void appendCommandResult(const QString &text);
    QString currentDeviceId() const;

signals:
    void commandRequested(const QString &deviceId, const QString &command,
                          const QJsonObject &params);
    void deviceSelectionChanged(const QString &deviceId);

private slots:
    void onGetStatus();
    void onSetLimit();
    void onReset();

private:
    QComboBox *m_deviceCombo = nullptr;
    QLabel *m_deviceIdLabel = nullptr;
    QLabel *m_roomLabel = nullptr;
    QLabel *m_statusLabel = nullptr;
    QLabel *m_voltageLabel = nullptr;
    QLabel *m_currentLabel = nullptr;
    QLabel *m_powerLabel = nullptr;
    QLabel *m_energyLabel = nullptr;
    QLabel *m_lastSeenLabel = nullptr;
    QPlainTextEdit *m_replyEdit = nullptr;
};

#endif // ROOMDETAILPAGE_H
