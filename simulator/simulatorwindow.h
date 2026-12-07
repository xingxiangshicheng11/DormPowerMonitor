#ifndef SIMULATORWINDOW_H
#define SIMULATORWINDOW_H

#include <QJsonObject>
#include <QMainWindow>
#include <QVector>

#include "virtualdevice.h"

class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;
class QTableWidget;
class QTimer;
class TcpClient;

// 独立运行的设备模拟器：12 个虚拟宿舍用电节点，经 TCP 向监控端上报。
class SimulatorWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit SimulatorWindow(QWidget *parent = nullptr);
    ~SimulatorWindow() override;

private slots:
    void onConnectClicked();
    void onClientConnected();
    void onClientDisconnected();
    void onClientMessage(const QJsonObject &message);
    void onTelemetryTick();
    void onHeartbeatTick();
    void onToggleSelected();
    void onAllOnline();
    void appendLog(const QString &text);

private:
    void buildUi();
    void initDevices();
    void refreshRow(int row);
    void refreshAllRows();
    void sendRegisterAll();
    void sendAck(const QString &deviceId, int seq, const QString &result);

    TcpClient *m_client = nullptr;
    QVector<VirtualDevice> m_devices;
    QTimer *m_telemetryTimer = nullptr;
    QTimer *m_heartbeatTimer = nullptr;

    QLineEdit *m_hostEdit = nullptr;
    QSpinBox *m_portSpin = nullptr;
    QSpinBox *m_intervalSpin = nullptr;
    QPushButton *m_connectButton = nullptr;
    QPushButton *m_toggleButton = nullptr;
    QPushButton *m_allOnlineButton = nullptr;
    QLabel *m_statusLabel = nullptr;
    QTableWidget *m_table = nullptr;
    QPlainTextEdit *m_log = nullptr;

    bool m_connected = false;
};

#endif // SIMULATORWINDOW_H
