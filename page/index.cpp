#include "index.h"
#include "ui_index.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDateTime>
#include <QFont>
#include <QFontDatabase>
#include <QFormLayout>
#include <QFrame>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QSerialPort>
#include <QSerialPortInfo>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QTextCursor>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>

IndexPage::IndexPage(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::index)
    , m_serialPort(new QSerialPort(this))
    , m_autoSendTimer(new QTimer(this))
{
    ui->setupUi(this);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(14, 12, 14, 12);
    root->setSpacing(10);
    setObjectName(QStringLiteral("serialAssistantPage"));
    setStyleSheet(QStringLiteral(
        "QWidget#serialAssistantPage { background: #f3f6fb; color: #17263b; font-size: 14pt; }"
        "QGroupBox { background: #ffffff; border: 1px solid #dbe4ef; border-radius: 10px;"
        " margin-top: 10px; padding: 12px 10px 10px 10px; font-size: 15pt; font-weight: 600; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 5px; color: #52647b; }"
        "QComboBox, QLineEdit, QPlainTextEdit { background: #ffffff; border: 1px solid #d4deea;"
        " border-radius: 7px; padding: 8px 10px; font-size: 14pt; selection-background-color: #2878d0; }"
        "QComboBox:focus, QLineEdit:focus, QPlainTextEdit:focus { border: 1px solid #3687df; }"
        "QPushButton { background: #ffffff; border: 1px solid #d4deea; border-radius: 6px;"
        " padding: 9px 15px; color: #263a52; font-size: 14pt; }"
        "QPushButton:hover { background: #edf5ff; border-color: #8bb7e8; }"
        "QPushButton:pressed { background: #dcecff; }"
        "QPushButton#primaryButton { background: #2476d2; color: #ffffff; border: 1px solid #2476d2;"
        " font-weight: 600; padding: 10px 18px; font-size: 14pt; }"
        "QPushButton#primaryButton:hover { background: #1767c2; }"
        "QPushButton#primaryButton:pressed { background: #1055a5; }"
        "QPushButton#primaryButton:disabled { background: #b9c8d9; color: #f5f7fa; border-color: #b9c8d9; }"
        "QFrame#connectionCard { background: #ffffff; border: 1px solid #dbe4ef; border-radius: 10px; }"
        "QToolButton#connectionToggle { color: #344b66; border: none; padding: 5px 2px; font-size: 16pt; font-weight: 600; }"
        "QToolButton#connectionToggle:hover { color: #1767c2; }"
        "QLabel#connectionStatus { color: #52647b; padding-left: 3px; }"
        "QLabel#connectionStatusBadge { border-radius: 12px; padding: 7px 13px; font-size: 12pt; font-weight: 600; }"));

    auto *title = new QLabel(tr("串口助手"), this);
    QFont titleFont = title->font();
    titleFont.setPointSize(titleFont.pointSize() + 6);
    titleFont.setBold(true);
    title->setFont(titleFont);
    auto *header = new QHBoxLayout;
    header->addWidget(title);
    header->addStretch();
    m_connectionStatusLabel = new QLabel(this);
    m_connectionStatusLabel->setObjectName(QStringLiteral("connectionStatusBadge"));
    header->addWidget(m_connectionStatusLabel, 0, Qt::AlignRight | Qt::AlignVCenter);
    root->addLayout(header);
    setConnectionStatus(tr("未连接"), false);

    auto *connectionCard = new QFrame(this);
    connectionCard->setObjectName(QStringLiteral("connectionCard"));
    auto *connectionCardLayout = new QVBoxLayout(connectionCard);
    connectionCardLayout->setContentsMargins(14, 10, 14, 14);
    connectionCardLayout->setSpacing(10);
    auto *connectionToggle = new QToolButton(connectionCard);
    connectionToggle->setObjectName(QStringLiteral("connectionToggle"));
    connectionToggle->setText(tr("串口连接"));
    connectionToggle->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    connectionToggle->setArrowType(Qt::DownArrow);
    connectionToggle->setCheckable(true);
    connectionToggle->setChecked(true);
    connectionCardLayout->addWidget(connectionToggle, 0, Qt::AlignLeft);

    auto *connectionContent = new QWidget(connectionCard);
    auto *connectionContentLayout = new QVBoxLayout(connectionContent);
    connectionContentLayout->setContentsMargins(0, 0, 0, 0);
    connectionContentLayout->setSpacing(10);
    auto *portRow = new QHBoxLayout;
    portRow->setSpacing(10);
    m_portCombo = new QComboBox(connectionContent);
    m_portCombo->setEditable(true);
    m_portCombo->setInsertPolicy(QComboBox::NoInsert);
    m_portCombo->lineEdit()->setPlaceholderText(tr("选择或输入端口"));
    m_portCombo->setFixedWidth(320);
    m_refreshButton = new QPushButton(tr("刷新设备"), connectionContent);
    m_baudCombo = new QComboBox(connectionContent);
    m_baudCombo->setEditable(true);
    m_baudCombo->addItems({"9600", "19200", "38400", "57600", "115200", "230400", "460800", "921600"});
    m_dataBitsCombo = new QComboBox(connectionContent);
    m_dataBitsCombo->addItems({"5", "6", "7", "8"});
    m_parityCombo = new QComboBox(connectionContent);
    m_parityCombo->addItems({"None", "Even", "Odd", "Space", "Mark"});
    m_stopBitsCombo = new QComboBox(connectionContent);
    m_stopBitsCombo->addItems({"1", "1.5", "2"});
    m_flowControlCombo = new QComboBox(connectionContent);
    m_flowControlCombo->addItems({"None", "Software", "Hardware"});
    m_openButton = new QPushButton(tr("打开串口"), connectionContent);
    m_openButton->setObjectName(QStringLiteral("primaryButton"));
    m_refreshButton->setToolTip(tr("重新扫描串口设备"));
    m_baudCombo->setFixedWidth(132);
    m_dataBitsCombo->setFixedWidth(88);
    m_parityCombo->setFixedWidth(132);
    m_stopBitsCombo->setFixedWidth(88);
    m_flowControlCombo->setFixedWidth(140);
    m_openButton->setFixedWidth(132);

    portRow->addWidget(new QLabel(tr("端口"), connectionContent));
    portRow->addWidget(m_portCombo);
    portRow->addWidget(m_refreshButton);
    portRow->addStretch();
    portRow->addWidget(m_openButton);
    connectionContentLayout->addLayout(portRow);

    auto *parameterRow = new QHBoxLayout;
    parameterRow->setSpacing(12);
    const auto addParameter = [connectionContent, parameterRow](const QString &label, QWidget *control, int width){
        auto *field = new QWidget(connectionContent);
        field->setFixedWidth(width);
        auto *fieldLayout = new QVBoxLayout(field);
        fieldLayout->setContentsMargins(0, 0, 0, 0);
        fieldLayout->setSpacing(4);
        auto *fieldLabel = new QLabel(label, field);
        fieldLabel->setStyleSheet(QStringLiteral("QLabel { color: #65768a; font-size: 12pt; }"));
        control->setParent(field);
        fieldLayout->addWidget(fieldLabel);
        fieldLayout->addWidget(control);
        parameterRow->addWidget(field);
    };
    addParameter(tr("波特率"), m_baudCombo, 132);
    addParameter(tr("数据位"), m_dataBitsCombo, 88);
    addParameter(tr("校验"), m_parityCombo, 132);
    addParameter(tr("停止位"), m_stopBitsCombo, 88);
    addParameter(tr("流控制"), m_flowControlCombo, 140);
    parameterRow->addStretch();
    connectionContentLayout->addLayout(parameterRow);
    connectionCardLayout->addWidget(connectionContent);
    connect(connectionToggle, &QToolButton::toggled, this, [connectionContent, connectionToggle](bool expanded){
        connectionContent->setVisible(expanded);
        connectionToggle->setArrowType(expanded ? Qt::DownArrow : Qt::RightArrow);
    });
    root->addWidget(connectionCard);

    m_receiveGroup = new QGroupBox(tr("接收区 · 未选择端口"), this);
    auto *receiveLayout = new QVBoxLayout(m_receiveGroup);
    m_receiveView = new QPlainTextEdit(m_receiveGroup);
    m_receiveView->setReadOnly(true);
    m_receiveView->setPlaceholderText(tr("串口接收到的数据会显示在这里"));
    m_receiveView->setLineWrapMode(QPlainTextEdit::WidgetWidth);
    m_receiveView->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    auto *receiveActions = new QHBoxLayout;
    m_statusLabel = new QLabel(tr("串口未打开"), m_receiveGroup);
    m_statusLabel->setObjectName(QStringLiteral("connectionStatus"));
    m_clearButton = new QPushButton(tr("清空接收区"), m_receiveGroup);
    receiveActions->addWidget(m_statusLabel);
    receiveActions->addStretch();
    receiveActions->addWidget(m_clearButton);
    receiveLayout->addWidget(m_receiveView, 1);
    receiveLayout->addLayout(receiveActions);
    root->addWidget(m_receiveGroup, 1);

    auto *sendGroup = new QGroupBox(tr("发送区"), this);
    auto *sendLayout = new QVBoxLayout(sendGroup);
    m_sendInput = new QPlainTextEdit(sendGroup);
    m_sendInput->setMaximumHeight(100);
    m_sendInput->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    m_sendInput->setPlaceholderText(tr("输入要发送的内容；HEX 模式示例：AA 55 01 02"));
    auto *sendActions = new QHBoxLayout;
    m_sendHexCheck = new QCheckBox(tr("HEX 发送"), sendGroup);
    m_sendButton = new QPushButton(tr("发送"), sendGroup);
    m_sendButton->setMinimumWidth(100);
    m_sendButton->setObjectName(QStringLiteral("primaryButton"));
    sendActions->addWidget(m_sendHexCheck);
    m_sendStatusLabel = new QLabel(sendGroup);
    m_sendStatusLabel->setObjectName(QStringLiteral("sendStatusLabel"));
    m_sendStatusLabel->setText(tr("请先打开串口后发送"));
    m_sendStatusLabel->setStyleSheet(QStringLiteral("QLabel#sendStatusLabel { color: #946200; font-weight: 600; padding-left: 8px; }"));
    m_sendButton->setEnabled(false);
    sendActions->addWidget(m_sendStatusLabel);
    sendActions->addStretch();
    sendActions->addWidget(m_sendButton);
    sendLayout->addWidget(m_sendInput);
    sendLayout->addLayout(sendActions);
    root->addWidget(sendGroup);

    connect(m_refreshButton, &QPushButton::clicked, this, &IndexPage::refreshPorts);
    connect(m_openButton, &QPushButton::clicked, this, &IndexPage::toggleSerialPort);
    connect(m_clearButton, &QPushButton::clicked, m_receiveView, &QPlainTextEdit::clear);
    connect(m_sendButton, &QPushButton::clicked, this, &IndexPage::sendData);
    connect(m_serialPort, &QSerialPort::readyRead, this, &IndexPage::receiveData);
    connect(m_serialPort, &QSerialPort::errorOccurred, this, [this](QSerialPort::SerialPortError error){
        if (error == QSerialPort::NoError)
            return;
        m_statusLabel->setText(tr("串口错误：%1").arg(m_serialPort->errorString()));
        setConnectionStatus(tr("通信错误"), false, true);
        m_sendButton->setEnabled(false);
        setSendStatus(tr("串口通信异常，请检查设备连接"), true);
    });
    connect(m_autoSendTimer, &QTimer::timeout, this, &IndexPage::sendData);
    connect(m_portCombo, &QComboBox::activated, this, &IndexPage::finishPortSelection);
    connect(m_portCombo->lineEdit(), &QLineEdit::editingFinished, this, &IndexPage::finishPortSelection);
    connect(m_portCombo, &QComboBox::currentTextChanged, this, [this](){ updateConfigFromUi(); });
    connect(m_baudCombo, &QComboBox::currentTextChanged, this, [this](){ updateConfigFromUi(); });
    connect(m_dataBitsCombo, &QComboBox::currentTextChanged, this, [this](){ updateConfigFromUi(); });
    connect(m_parityCombo, &QComboBox::currentTextChanged, this, [this](){ updateConfigFromUi(); });
    connect(m_stopBitsCombo, &QComboBox::currentTextChanged, this, [this](){ updateConfigFromUi(); });
    connect(m_flowControlCombo, &QComboBox::currentTextChanged, this, [this](){ updateConfigFromUi(); });
    connect(m_sendHexCheck, &QCheckBox::toggled, this, [this](){ updateConfigFromUi(); });

    refreshPorts();
}

IndexPage::~IndexPage()
{
    if (m_serialPort->isOpen())
        m_serialPort->close();
    delete ui;
}

void IndexPage::setConfig(const QJsonObject &config)
{
    m_loadingConfig = true;
    m_config = config;
    const QJsonObject serial = config.value("serial").toObject();
    const QJsonObject send = config.value("send").toObject();
    const QJsonObject receive = config.value("receive").toObject();

    const QString previousPort = m_portCombo->currentText().trimmed();
    const QString configuredPort = serial.value("portName").toString().trimmed();
    const int configuredIndex = m_detectedPortNames.indexOf(configuredPort);
    if (configuredIndex >= 0 || !m_detectedPortNames.isEmpty())
        m_portCombo->setCurrentIndex(qMax(0, configuredIndex));
    else
        m_portCombo->setEditText(configuredPort);
    if (previousPort != m_portCombo->currentText().trimmed())
        finishPortSelection();
    m_baudCombo->setCurrentText(QString::number(serial.value("baudRate").toInt(115200)));
    m_dataBitsCombo->setCurrentText(QString::number(serial.value("dataBits").toInt(8)));
    m_parityCombo->setCurrentText(serial.value("parity").toString("None"));
    m_stopBitsCombo->setCurrentText(serial.value("stopBits").isString()
                                        ? serial.value("stopBits").toString()
                                        : QString::number(serial.value("stopBits").toDouble(1)));
    m_flowControlCombo->setCurrentText(serial.value("flowControl").toString("None"));
    m_sendHexCheck->setChecked(send.value("sendHex").toBool());
    m_receiveView->setLineWrapMode(receive.value("autoWrap").toBool(true)
                                       ? QPlainTextEdit::WidgetWidth
                                       : QPlainTextEdit::NoWrap);

    if (m_autoSendTimer->isActive())
        m_autoSendTimer->stop();
    if (m_serialPort->isOpen() && send.value("autoSend").toBool()) {
        m_autoSendTimer->start(qMax(10, send.value("autoSendIntervalMs").toInt(1000)));
    }
    m_loadingConfig = false;
}

QJsonObject IndexPage::config() const
{
    return m_config;
}

void IndexPage::refreshPorts()
{
    const QSignalBlocker blocker(m_portCombo);
    const QString current = m_portCombo->currentText().trimmed();
    const bool wasDetected = m_detectedPortNames.contains(current);
    m_portCombo->clear();
    const auto ports = QSerialPortInfo::availablePorts();
    m_detectedPortCount = ports.size();
    m_detectedPortNames.clear();
    for (const QSerialPortInfo &port : ports) {
        m_portCombo->addItem(port.portName());
        m_detectedPortNames.append(port.portName());
        const QString details = port.description().isEmpty()
                                    ? port.systemLocation()
                                    : QStringLiteral("%1\n%2").arg(port.description(), port.systemLocation());
        m_portCombo->setItemData(m_portCombo->count() - 1, details, Qt::ToolTipRole);
    }
    const int currentIndex = m_detectedPortNames.indexOf(current);
    if (currentIndex >= 0)
        m_portCombo->setCurrentIndex(currentIndex);
    else if (m_serialPort->isOpen() || (!wasDetected && !current.isEmpty()))
        m_portCombo->setEditText(current);
    else
        m_portCombo->setCurrentIndex(m_detectedPortNames.isEmpty() ? -1 : 0);

    const QString selectedPort = m_portCombo->currentText().trimmed();
    if (selectedPort != m_receivePortName) {
        if (!m_receivePortName.isEmpty())
            m_receiveHistory.insert(m_receivePortName, m_receiveView->toPlainText());
        m_receivePortName = selectedPort;
        m_receiveGroup->setTitle(selectedPort.isEmpty()
                                     ? tr("接收区 · 未选择端口")
                                     : tr("接收区 · %1").arg(selectedPort));
        m_receiveView->setPlainText(m_receiveHistory.value(selectedPort));
        m_receiveView->moveCursor(QTextCursor::End);
    }

    if (!m_serialPort->isOpen()) {
        if (m_detectedPortCount == 0) {
            setConnectionStatus(tr("未发现串口"), false);
            m_connectionStatusLabel->setToolTip(tr("系统当前没有枚举到串口端口。插入设备后，请点击刷新设备。"));
        } else {
            setConnectionStatus(tr("未连接 · 系统端口 %1 个").arg(m_detectedPortCount), false);
            QStringList details;
            for (const QSerialPortInfo &port : ports) {
                const QString description = port.description().isEmpty()
                                                ? port.portName()
                                                : QStringLiteral("%1（%2）").arg(port.portName(), port.description());
                details.append(description + QStringLiteral(" — ") + port.systemLocation());
            }
            m_connectionStatusLabel->setToolTip(tr("系统枚举到的串口端口：\n%1")
                                                    .arg(details.join(QStringLiteral("\n"))));
        }
    }
}

void IndexPage::finishPortSelection()
{
    if (m_serialPort->isOpen() && m_serialPort->portName() != m_portCombo->currentText().trimmed())
        closeSerialPort();
    refreshPorts();
}

void IndexPage::closeSerialPort()
{
    m_autoSendTimer->stop();
    m_serialPort->close();
    m_openButton->setText(tr("打开串口"));
    m_statusLabel->setText(tr("串口未打开"));
    m_sendButton->setEnabled(false);
    setSendStatus(tr("串口已关闭，请先打开串口"));
}

void IndexPage::toggleSerialPort()
{
    if (m_serialPort->isOpen()) {
        closeSerialPort();
        refreshPorts();
        return;
    }

    const QString portName = m_portCombo->currentText().trimmed();
    if (portName.isEmpty()) {
        m_statusLabel->setText(tr("请选择或输入串口。插入设备后可点击刷新设备。"));
        return;
    }
    m_serialPort->setPortName(portName);
    m_serialPort->setBaudRate(m_baudCombo->currentText().toInt());
    m_serialPort->setDataBits(static_cast<QSerialPort::DataBits>(m_dataBitsCombo->currentText().toInt()));

    const QString parity = m_parityCombo->currentText();
    m_serialPort->setParity(parity == "Even" ? QSerialPort::EvenParity
                              : parity == "Odd" ? QSerialPort::OddParity
                              : parity == "Space" ? QSerialPort::SpaceParity
                              : parity == "Mark" ? QSerialPort::MarkParity
                                                  : QSerialPort::NoParity);

    const QString stopBits = m_stopBitsCombo->currentText();
    m_serialPort->setStopBits(stopBits == "1.5" ? QSerialPort::OneAndHalfStop
                               : stopBits == "2" ? QSerialPort::TwoStop
                                                   : QSerialPort::OneStop);

    const QString flow = m_flowControlCombo->currentText();
    m_serialPort->setFlowControl(flow == "Software" ? QSerialPort::SoftwareControl
                                  : flow == "Hardware" ? QSerialPort::HardwareControl
                                                        : QSerialPort::NoFlowControl);

    if (!m_serialPort->open(QIODevice::ReadWrite)) {
        m_statusLabel->setText(tr("打开失败：%1").arg(m_serialPort->errorString()));
        setConnectionStatus(tr("打开失败"), false, true);
        m_sendButton->setEnabled(false);
        setSendStatus(tr("打开失败，请检查端口和接线"), true);
        return;
    }
    m_openButton->setText(tr("关闭串口"));
    m_statusLabel->setText(tr("已连接：%1").arg(m_serialPort->portName()));
    setConnectionStatus(tr("已连接 · %1").arg(m_serialPort->portName()), true);
    m_sendButton->setEnabled(true);
    setSendStatus(tr("串口已连接，可以发送"), false, true);
    const QJsonObject send = m_config.value("send").toObject();
    if (send.value("autoSend").toBool())
        m_autoSendTimer->start(qMax(10, send.value("autoSendIntervalMs").toInt(1000)));
    updateConfigFromUi();
}

void IndexPage::receiveData()
{
    const QByteArray data = m_serialPort->readAll();
    if (data.isEmpty())
        return;

    const QJsonObject receive = m_config.value("receive").toObject();
    QString text = receive.value("showHex").toBool()
                       ? QString::fromLatin1(data.toHex(' ').toUpper())
                       : QString::fromUtf8(data);
    if (receive.value("showTimestamp").toBool(true))
        text.prepend(QStringLiteral("[%1] ").arg(QDateTime::currentDateTime().toString("HH:mm:ss.zzz")));
    appendReceiveText(text);
}

void IndexPage::sendData()
{
    if (!m_serialPort->isOpen()) {
        m_statusLabel->setText(tr("请先打开串口"));
        setSendStatus(tr("请先打开串口后发送"), true);
        return;
    }

    QByteArray data;
    const QString text = m_sendInput->toPlainText();
    if (m_sendHexCheck->isChecked()) {
        QString hex = text;
        hex.remove(QRegularExpression(QStringLiteral("[^0-9A-Fa-f]")));
        if (hex.size() % 2 != 0) {
            setSendStatus(tr("HEX 数据需要成对输入"), true);
            return;
        }
        data = QByteArray::fromHex(hex.toLatin1());
    } else {
        data = text.toUtf8();
    }

    const QString newline = m_config.value("send").toObject().value("newline").toString("CRLF");
    if (newline == "CRLF")
        data.append("\r\n");
    else if (newline == "LF")
        data.append('\n');
    else if (newline == "CR")
        data.append('\r');

    const qint64 written = m_serialPort->write(data);
    if (written < 0) {
        setSendStatus(tr("发送失败：%1").arg(m_serialPort->errorString()), true);
        return;
    }

    if (m_config.value("receive").toObject().value("showSendEcho").toBool(true)) {
        QString echo = m_sendHexCheck->isChecked()
                           ? QString::fromLatin1(data.toHex(' ').toUpper())
                           : QString::fromUtf8(data);
        appendReceiveText(QStringLiteral("[TX] ") + echo.trimmed());
    }
    setSendStatus(tr("已发送 %1 字节").arg(written), false, true);
}

void IndexPage::appendReceiveText(const QString &text)
{
    m_receiveView->appendPlainText(text);
}

void IndexPage::setConnectionStatus(const QString &text, bool connected, bool error)
{
    m_connectionStatusLabel->setText(QStringLiteral("●  ") + text);
    const QString foreground = error ? QStringLiteral("#b42318")
                               : connected ? QStringLiteral("#157347")
                                           : QStringLiteral("#617187");
    const QString background = error ? QStringLiteral("#fff0ef")
                               : connected ? QStringLiteral("#e9f8f0")
                                           : QStringLiteral("#edf1f6");
    m_connectionStatusLabel->setStyleSheet(
        QStringLiteral("QLabel#connectionStatusBadge { color: %1; background: %2; border-radius: 12px; padding: 7px 13px; font-size: 12pt; font-weight: 600; }")
            .arg(foreground, background));
}

void IndexPage::setSendStatus(const QString &text, bool error, bool success)
{
    m_sendStatusLabel->setText(text);
    const QString color = error ? QStringLiteral("#b42318")
                          : success ? QStringLiteral("#157347")
                                    : QStringLiteral("#946200");
    m_sendStatusLabel->setStyleSheet(
        QStringLiteral("QLabel#sendStatusLabel { color: %1; font-weight: 600; padding-left: 8px; }")
            .arg(color));
}

void IndexPage::updateConfigFromUi()
{
    if (m_loadingConfig)
        return;

    QJsonObject serial = m_config.value("serial").toObject();
    serial.insert("portName", m_portCombo->currentText());
    serial.insert("baudRate", m_baudCombo->currentText().toInt());
    serial.insert("dataBits", m_dataBitsCombo->currentText().toInt());
    serial.insert("parity", m_parityCombo->currentText());
    const QString stopBits = m_stopBitsCombo->currentText();
    serial.insert("stopBits", stopBits == "1.5" ? QJsonValue(1.5) : QJsonValue(stopBits.toInt()));
    serial.insert("flowControl", m_flowControlCombo->currentText());
    QJsonObject send = m_config.value("send").toObject();
    send.insert("sendHex", m_sendHexCheck->isChecked());
    m_config.insert("serial", serial);
    m_config.insert("send", send);
    emit configChanged(m_config);
}
