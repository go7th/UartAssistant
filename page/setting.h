#ifndef SETTING_H
#define SETTING_H

#include <QWidget>
#include <QJsonObject>

class QCheckBox;
class QComboBox;
class QLineEdit;
class QListWidget;
class QSpinBox;
class QStackedWidget;

namespace Ui {
class setting;
}

class setting : public QWidget
{
    Q_OBJECT

public:
    explicit setting(QWidget *parent = nullptr);
    ~setting();

    void setConfig(const QJsonObject &config);
    QJsonObject config() const;

signals:
    void configChanged(const QJsonObject &config);

private:
    Ui::setting *ui;
    QJsonObject m_config;

    QListWidget *m_navigation = nullptr;
    QStackedWidget *m_pages = nullptr;

    QLineEdit *m_portName = nullptr;
    QSpinBox *m_baudRate = nullptr;
    QComboBox *m_dataBits = nullptr;
    QComboBox *m_parity = nullptr;
    QComboBox *m_stopBits = nullptr;
    QComboBox *m_flowControl = nullptr;

    QCheckBox *m_showHex = nullptr;
    QCheckBox *m_showTimestamp = nullptr;
    QCheckBox *m_autoWrap = nullptr;
    QCheckBox *m_showSendEcho = nullptr;
    QCheckBox *m_sendHex = nullptr;
    QComboBox *m_newline = nullptr;
    QCheckBox *m_autoSend = nullptr;
    QSpinBox *m_autoSendInterval = nullptr;

    QCheckBox *m_saveToFile = nullptr;
    QLineEdit *m_logPath = nullptr;
    bool m_loadingConfig = false;

    void updateConfigFromUi();
};

#endif // SETTING_H
