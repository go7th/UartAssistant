#include "setting.h"
#include "ui_setting.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QSpinBox>
#include <QStackedWidget>
#include <QVBoxLayout>

namespace {
QJsonObject nestedObject(const QJsonObject &root, const QString &key)
{
    return root.value(key).toObject();
}

QWidget *makePage(const QString &title, QWidget *content, QWidget *parent)
{
    auto *page = new QWidget(parent);
    auto *layout = new QVBoxLayout(page);
    auto *heading = new QLabel(title, page);
    QFont font = heading->font();
    font.setPointSize(font.pointSize() + 3);
    font.setBold(true);
    heading->setFont(font);
    layout->addWidget(heading);
    layout->addWidget(content);
    layout->addStretch();
    return page;
}
}

setting::setting(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::setting)
{
    ui->setupUi(this);

    auto *rootLayout = new QHBoxLayout(this);
    rootLayout->setContentsMargins(12, 12, 12, 12);
    m_navigation = new QListWidget(this);
    m_navigation->setFixedWidth(145);
    m_navigation->addItems({tr("发送接收"), tr("串口"), tr("日志")});
    m_pages = new QStackedWidget(this);
    rootLayout->addWidget(m_navigation);
    rootLayout->addWidget(m_pages, 1);

    // 发送接收页
    auto *sendReceiveContent = new QWidget(m_pages);
    auto *sendReceiveLayout = new QVBoxLayout(sendReceiveContent);
    auto *receiveGroup = new QGroupBox(tr("接收显示"), sendReceiveContent);
    auto *receiveLayout = new QVBoxLayout(receiveGroup);
    m_showHex = new QCheckBox(tr("以 HEX 格式显示接收数据"), receiveGroup);
    m_showTimestamp = new QCheckBox(tr("显示时间戳"), receiveGroup);
    m_autoWrap = new QCheckBox(tr("自动换行"), receiveGroup);
    m_showSendEcho = new QCheckBox(tr("显示发送回显"), receiveGroup);
    receiveLayout->addWidget(m_showHex);
    receiveLayout->addWidget(m_showTimestamp);
    receiveLayout->addWidget(m_autoWrap);
    receiveLayout->addWidget(m_showSendEcho);

    auto *sendGroup = new QGroupBox(tr("发送设置"), sendReceiveContent);
    auto *sendForm = new QFormLayout(sendGroup);
    m_sendHex = new QCheckBox(tr("以 HEX 格式发送"), sendGroup);
    m_newline = new QComboBox(sendGroup);
    m_newline->addItems({QStringLiteral("CRLF"), QStringLiteral("LF"), QStringLiteral("CR"), tr("无")});
    m_autoSend = new QCheckBox(tr("启用定时发送"), sendGroup);
    m_autoSendInterval = new QSpinBox(sendGroup);
    m_autoSendInterval->setRange(10, 3600000);
    m_autoSendInterval->setSuffix(tr(" 毫秒"));
    sendForm->addRow(m_sendHex);
    sendForm->addRow(tr("行尾符"), m_newline);
    sendForm->addRow(m_autoSend);
    sendForm->addRow(tr("发送间隔"), m_autoSendInterval);
    sendReceiveLayout->addWidget(receiveGroup);
    sendReceiveLayout->addWidget(sendGroup);
    m_pages->addWidget(makePage(tr("发送接收"), sendReceiveContent, m_pages));

    // 串口页
    auto *serialContent = new QWidget(m_pages);
    auto *serialForm = new QFormLayout(serialContent);
    m_portName = new QLineEdit(serialContent);
    m_baudRate = new QSpinBox(serialContent);
    m_baudRate->setRange(1, 4000000);
    m_dataBits = new QComboBox(serialContent);
    m_dataBits->addItems({"5", "6", "7", "8"});
    m_parity = new QComboBox(serialContent);
    m_parity->addItems({"None", "Even", "Odd", "Space", "Mark"});
    m_stopBits = new QComboBox(serialContent);
    m_stopBits->addItems({"1", "1.5", "2"});
    m_flowControl = new QComboBox(serialContent);
    m_flowControl->addItems({"None", "Software", "Hardware"});
    serialForm->addRow(tr("端口"), m_portName);
    serialForm->addRow(tr("波特率"), m_baudRate);
    serialForm->addRow(tr("数据位"), m_dataBits);
    serialForm->addRow(tr("校验位"), m_parity);
    serialForm->addRow(tr("停止位"), m_stopBits);
    serialForm->addRow(tr("流控制"), m_flowControl);
    m_pages->addWidget(makePage(tr("串口"), serialContent, m_pages));

    // 日志页
    auto *logContent = new QWidget(m_pages);
    auto *logForm = new QFormLayout(logContent);
    m_saveToFile = new QCheckBox(tr("保存接收日志到文件"), logContent);
    m_logPath = new QLineEdit(logContent);
    logForm->addRow(m_saveToFile);
    logForm->addRow(tr("日志文件"), m_logPath);
    m_pages->addWidget(makePage(tr("日志"), logContent, m_pages));

    connect(m_navigation, &QListWidget::currentRowChanged,
            m_pages, &QStackedWidget::setCurrentIndex);
    m_navigation->setCurrentRow(0);

    const auto update = [this](){ updateConfigFromUi(); };
    connect(m_portName, &QLineEdit::textChanged, this, update);
    connect(m_baudRate, &QSpinBox::valueChanged, this, update);
    connect(m_dataBits, &QComboBox::currentTextChanged, this, update);
    connect(m_parity, &QComboBox::currentTextChanged, this, update);
    connect(m_stopBits, &QComboBox::currentTextChanged, this, update);
    connect(m_flowControl, &QComboBox::currentTextChanged, this, update);
    connect(m_showHex, &QCheckBox::toggled, this, update);
    connect(m_showTimestamp, &QCheckBox::toggled, this, update);
    connect(m_autoWrap, &QCheckBox::toggled, this, update);
    connect(m_showSendEcho, &QCheckBox::toggled, this, update);
    connect(m_sendHex, &QCheckBox::toggled, this, update);
    connect(m_newline, &QComboBox::currentTextChanged, this, update);
    connect(m_autoSend, &QCheckBox::toggled, this, update);
    connect(m_autoSendInterval, &QSpinBox::valueChanged, this, update);
    connect(m_saveToFile, &QCheckBox::toggled, this, update);
    connect(m_logPath, &QLineEdit::textChanged, this, update);

}

setting::~setting()
{
    delete ui;
}

void setting::setConfig(const QJsonObject &config)
{
    m_loadingConfig = true;
    m_config = config;

    const QJsonObject serial = nestedObject(config, QStringLiteral("serial"));
    const QJsonObject receive = nestedObject(config, QStringLiteral("receive"));
    const QJsonObject send = nestedObject(config, QStringLiteral("send"));
    const QJsonObject log = nestedObject(config, QStringLiteral("log"));

    m_portName->setText(serial.value("portName").toString());
    m_baudRate->setValue(serial.value("baudRate").toInt(115200));
    m_dataBits->setCurrentText(QString::number(serial.value("dataBits").toInt(8)));
    m_parity->setCurrentText(serial.value("parity").toString("None"));
    m_stopBits->setCurrentText(serial.value("stopBits").isString()
                                   ? serial.value("stopBits").toString()
                                   : QString::number(serial.value("stopBits").toDouble(1)));
    m_flowControl->setCurrentText(serial.value("flowControl").toString("None"));

    m_showHex->setChecked(receive.value("showHex").toBool());
    m_showTimestamp->setChecked(receive.value("showTimestamp").toBool(true));
    m_autoWrap->setChecked(receive.value("autoWrap").toBool(true));
    m_showSendEcho->setChecked(receive.value("showSendEcho").toBool(true));
    m_sendHex->setChecked(send.value("sendHex").toBool());
    m_newline->setCurrentText(send.value("newline").toString("CRLF"));
    m_autoSend->setChecked(send.value("autoSend").toBool());
    m_autoSendInterval->setValue(send.value("autoSendIntervalMs").toInt(1000));

    m_saveToFile->setChecked(log.value("saveToFile").toBool());
    m_logPath->setText(log.value("logPath").toString("uart-log.txt"));
    m_loadingConfig = false;
}

QJsonObject setting::config() const
{
    return m_config;
}

void setting::updateConfigFromUi()
{
    if (m_loadingConfig)
        return;

    QJsonObject serial = nestedObject(m_config, QStringLiteral("serial"));
    serial.insert(QStringLiteral("portName"), m_portName->text());
    serial.insert(QStringLiteral("baudRate"), m_baudRate->value());
    serial.insert(QStringLiteral("dataBits"), m_dataBits->currentText().toInt());
    serial.insert(QStringLiteral("parity"), m_parity->currentText());
    const QString stopBitsText = m_stopBits->currentText();
    serial.insert(QStringLiteral("stopBits"), stopBitsText == QStringLiteral("1.5")
                                                   ? QJsonValue(1.5)
                                                   : QJsonValue(stopBitsText.toInt()));
    serial.insert(QStringLiteral("flowControl"), m_flowControl->currentText());

    QJsonObject receive = nestedObject(m_config, QStringLiteral("receive"));
    receive.insert(QStringLiteral("showHex"), m_showHex->isChecked());
    receive.insert(QStringLiteral("showTimestamp"), m_showTimestamp->isChecked());
    receive.insert(QStringLiteral("autoWrap"), m_autoWrap->isChecked());
    receive.insert(QStringLiteral("showSendEcho"), m_showSendEcho->isChecked());

    QJsonObject send = nestedObject(m_config, QStringLiteral("send"));
    send.insert(QStringLiteral("sendHex"), m_sendHex->isChecked());
    send.insert(QStringLiteral("newline"), m_newline->currentText());
    send.insert(QStringLiteral("autoSend"), m_autoSend->isChecked());
    send.insert(QStringLiteral("autoSendIntervalMs"), m_autoSendInterval->value());

    QJsonObject log = nestedObject(m_config, QStringLiteral("log"));
    log.insert(QStringLiteral("saveToFile"), m_saveToFile->isChecked());
    log.insert(QStringLiteral("logPath"), m_logPath->text());

    m_config.insert(QStringLiteral("serial"), serial);
    m_config.insert(QStringLiteral("receive"), receive);
    m_config.insert(QStringLiteral("send"), send);
    m_config.insert(QStringLiteral("log"), log);
    emit configChanged(m_config);
}
