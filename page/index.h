#ifndef INDEX_H
#define INDEX_H

#include <QWidget>
#include <QHash>
#include <QJsonObject>
#include <QStringList>

class QCheckBox;
class QComboBox;
class QGroupBox;
class QPlainTextEdit;
class QPushButton;
class QSerialPort;
class QTimer;
class QLabel;

namespace Ui {
class index;
}

class IndexPage : public QWidget
{
    Q_OBJECT

public:
    explicit IndexPage(QWidget *parent = nullptr);
    ~IndexPage();

    void setConfig(const QJsonObject &config);
    QJsonObject config() const;

signals:
    void configChanged(const QJsonObject &config);

private:
    Ui::index *ui;
    QJsonObject m_config;
    QSerialPort *m_serialPort = nullptr;
    QTimer *m_autoSendTimer = nullptr;

    QComboBox *m_portCombo = nullptr;
    QComboBox *m_baudCombo = nullptr;
    QComboBox *m_dataBitsCombo = nullptr;
    QComboBox *m_parityCombo = nullptr;
    QComboBox *m_stopBitsCombo = nullptr;
    QComboBox *m_flowControlCombo = nullptr;
    QGroupBox *m_receiveGroup = nullptr;
    QPushButton *m_openButton = nullptr;
    QPushButton *m_sendButton = nullptr;
    QPushButton *m_refreshButton = nullptr;
    QPushButton *m_clearButton = nullptr;
    QPlainTextEdit *m_receiveView = nullptr;
    QPlainTextEdit *m_sendInput = nullptr;
    QCheckBox *m_sendHexCheck = nullptr;
    QLabel *m_statusLabel = nullptr;
    QLabel *m_sendStatusLabel = nullptr;
    QLabel *m_connectionStatusLabel = nullptr;
    int m_detectedPortCount = 0;
    QStringList m_detectedPortNames;
    QString m_receivePortName;
    QHash<QString, QString> m_receiveHistory;
    bool m_loadingConfig = false;

    void refreshPorts();
    void finishPortSelection();
    void closeSerialPort();
    void toggleSerialPort();
    void receiveData();
    void sendData();
    void appendReceiveText(const QString &text);
    void setConnectionStatus(const QString &text, bool connected, bool error = false);
    void setSendStatus(const QString &text, bool error = false, bool success = false);
    void updateConfigFromUi();
};

#endif // INDEX_H
