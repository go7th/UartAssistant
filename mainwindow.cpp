#include "mainwindow.h"
#include "./ui_mainwindow.h"
#include "page/index.h"
#include "page/setting.h"

#include <QDialog>
#include <QDebug>
#include <QFile>
#include <QFileDialog>
#include <QIcon>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QLabel>
#include <QMessageBox>
#include <QDialogButtonBox>
#include <QFrame>
#include <QGuiApplication>
#include <QSaveFile>
#include <QScreen>
#include <QScrollArea>
#include <QStatusBar>
#include <QTextBrowser>
#include <QTextDocument>
#include <QTimer>
#include <QVBoxLayout>
#include <QtMath>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    setWindowTitle(tr("UartAssistant - 串口助手"));
    setWindowIcon(QIcon(QStringLiteral(":/icons/uart-assistant.png")));
    if (QScreen *screen = QGuiApplication::primaryScreen()) {
        const QRect available = screen->availableGeometry();
        resize(qMin(1080, qRound(available.width() * 0.9)),
               qMin(760, qRound(available.height() * 0.88)));
    } else {
        resize(1080, 760);
    }
    loadDefaultConfig();
    m_configSaveTimer = new QTimer(this);
    m_configSaveTimer->setSingleShot(true);
    m_configSaveTimer->setInterval(400);
    connect(m_configSaveTimer, &QTimer::timeout, this, [this](){
        QString error;
        if (!saveConfigToFile(&error)) {
            qWarning() << "[config] save failed:" << error;
            if (!m_configSaveWarningShown) {
                m_configSaveWarningShown = true;
                QMessageBox::warning(this, tr("配置保存失败"),
                                     tr("无法写入项目 setting.json：%1").arg(error));
            }
        } else {
            m_configSaveWarningShown = false;
        }
    });

    auto *pageScroll = new QScrollArea(this);
    pageScroll->setObjectName(QStringLiteral("pageScroll"));
    pageScroll->setWidgetResizable(true);
    pageScroll->setFrameShape(QFrame::NoFrame);
    pageScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    pageScroll->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_index = new IndexPage;
    pageScroll->setWidget(m_index);
    setCentralWidget(pageScroll);
    m_index->setConfig(m_config);
    connect(m_index, &IndexPage::configChanged, this, [this](const QJsonObject &config){
        m_config = config;
        scheduleConfigSave();
    });
    statusBar()->hide();

    auto *bar = menuBar();
    auto *settingMenu = bar->addMenu(tr("设置"));
    auto *importMenu = bar->addMenu(tr("导入配置"));
    auto *helpMenu = bar->addMenu(tr("帮助"));

    auto *actOpenSetting = settingMenu->addAction(tr("打开设置"));
    auto *actImportFile = importMenu->addAction(tr("导入配置文件"));
    auto *actHelpDoc = helpMenu->addAction(tr("使用说明"));
    auto *actAbout = helpMenu->addAction(tr("关于"));

    connect(actImportFile, &QAction::triggered, this, [this](){
        const QString file = QFileDialog::getOpenFileName(this, tr("导入 JSON 配置"), QString(),
                                                          tr("JSON 配置 (*.json);;所有文件 (*)"));
        if (!file.isEmpty())
            QTimer::singleShot(0, this, [this, file](){ importConfigFromFile(file); });
    });

    connect(actOpenSetting, &QAction::triggered, this, [this](){
        if (m_settingDialog) {
            m_settingDialog->show();
            m_settingDialog->raise();
            m_settingDialog->activateWindow();
            return;
        }

        auto *dialog = new QDialog(this);
        m_settingDialog = dialog;
        dialog->setAttribute(Qt::WA_DeleteOnClose);
        dialog->setWindowTitle(tr("设置"));
        dialog->resize(760, 520);
        auto *page = new setting(dialog);
        page->setConfig(m_config);
        connect(page, &setting::configChanged, this, [this](const QJsonObject &config){
            m_config = config;
            if (m_index)
                m_index->setConfig(config);
            scheduleConfigSave();
        });
        auto *layout = new QVBoxLayout(dialog);
        layout->addWidget(page);
        dialog->show();
        dialog->raise();
        dialog->activateWindow();
    });

    connect(actHelpDoc, &QAction::triggered, this, [this](){
        qInfo() << "[help] action triggered";
        QTimer::singleShot(0, this, [this](){
            qInfo() << "[help] deferred callback started";
            if (m_helpDialog) {
                qInfo() << "[help] dialog already open; raising it";
                m_helpDialog->show();
                m_helpDialog->raise();
                m_helpDialog->activateWindow();
                return;
            }

            QFile file(":/doc/help.md");
            const bool opened = file.open(QIODevice::ReadOnly);
            qInfo() << "[help] resource open:" << opened << "error:" << file.errorString();
            if (!opened) {
                QMessageBox::warning(this, tr("打开失败"),
                                     tr("无法读取内置使用说明：%1").arg(file.errorString()));
                return;
            }

            // 使用非模态窗口，避免 macOS 菜单触发的模态 exec() 立即返回。
            auto *dialog = new QDialog;
            m_helpDialog = dialog;
            dialog->setAttribute(Qt::WA_DeleteOnClose);
            dialog->setWindowTitle(tr("使用说明"));
            dialog->resize(760, 620);
            auto *browser = new QTextBrowser(dialog);
            browser->setOpenExternalLinks(true);
            const QByteArray markdown = file.readAll();
            if (markdown.isEmpty()) {
                qWarning() << "[help] resource is empty";
                delete dialog;
                m_helpDialog = nullptr;
                QMessageBox::warning(this, tr("打开失败"), tr("使用说明文件内容为空。"));
                return;
            }
            qInfo() << "[help] markdown bytes:" << markdown.size();
            browser->document()->setMarkdown(QString::fromUtf8(markdown));
            qInfo() << "[help] rendered html chars:" << browser->document()->toHtml().size();
            auto *layout = new QVBoxLayout(dialog);
            layout->addWidget(browser);
            qInfo() << "[help] showing non-modal dialog";
            dialog->show();
            dialog->raise();
            dialog->activateWindow();
            qInfo() << "[help] dialog visible:" << dialog->isVisible();
        });
    });

    connect(actAbout, &QAction::triggered, this, [this](){
        QMessageBox::about(this, tr("关于"), tr("UartAssistant 0.1\nQt 串口调试助手"));
    });
}

MainWindow::~MainWindow()
{
    if (m_configSaveTimer && m_configSaveTimer->isActive()) {
        m_configSaveTimer->stop();
        QString error;
        if (!saveConfigToFile(&error))
            qWarning() << "[config] final save failed:" << error;
    }
    delete ui;
}

void MainWindow::loadDefaultConfig()
{
    QFile file(configFilePath());
    if (!file.open(QIODevice::ReadOnly)) {
        qWarning() << "[config] cannot read" << file.fileName() << file.errorString();
        return;
    }

    QJsonParseError error;
    const QByteArray contents = file.readAll();
    file.close();
    const QJsonDocument document = QJsonDocument::fromJson(contents, &error);
    if (error.error == QJsonParseError::NoError && document.isObject())
        m_config = document.object();
    else
        qWarning() << "[config] invalid JSON in" << file.fileName() << error.errorString();
}

QString MainWindow::configFilePath() const
{
    return QString::fromUtf8(UART_ASSISTANT_CONFIG_FILE_PATH);
}

void MainWindow::scheduleConfigSave()
{
    if (m_configSaveTimer)
        m_configSaveTimer->start();
}

bool MainWindow::saveConfigToFile(QString *error)
{
    QSaveFile file(configFilePath());
    if (!file.open(QIODevice::WriteOnly)) {
        if (error)
            *error = file.errorString();
        return false;
    }

    const QByteArray json = QJsonDocument(m_config).toJson(QJsonDocument::Indented);
    if (file.write(json) != json.size()) {
        if (error)
            *error = file.errorString();
        file.cancelWriting();
        return false;
    }

    if (!file.commit()) {
        if (error)
            *error = file.errorString();
        return false;
    }
    return true;
}

void MainWindow::importConfigFromFile(const QString &filePath)
{
    qInfo() << "[import] selected file:" << filePath;
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        showImportNotice(tr("导入失败"), tr("无法打开文件：%1").arg(file.errorString()), true);
        return;
    }

    QJsonParseError error;
    const QByteArray contents = file.readAll();
    file.close();
    const QJsonDocument document = QJsonDocument::fromJson(contents, &error);
    qInfo() << "[import] bytes:" << contents.size() << "parse error:" << error.errorString();
    if (error.error != QJsonParseError::NoError || !document.isObject()) {
        const QString reason = error.error == QJsonParseError::NoError
                                   ? tr("JSON 顶层必须是对象")
                                   : tr("JSON 语法错误（位置 %1）：%2").arg(error.offset).arg(error.errorString());
        showImportNotice(tr("导入失败"), reason, true);
        return;
    }

    // 先完成解析，再整体替换，避免错误文件造成部分配置更新。
    m_config = document.object();
    if (m_index)
        m_index->setConfig(m_config);

    QString saveError;
    if (!saveConfigToFile(&saveError)) {
        showImportNotice(tr("保存失败"),
                         tr("配置已加载到当前运行状态，但未能写回 setting.json：%1").arg(saveError), true);
        return;
    }
    m_configSaveWarningShown = false;

    qInfo() << "[import] config saved to:" << configFilePath();
    showImportNotice(tr("导入完成"), tr("配置已加载，并保存到项目 setting.json。"), false);
}

void MainWindow::showImportNotice(const QString &title, const QString &message, bool error)
{
    if (m_importNotice)
        m_importNotice->close();

    auto *notice = new QDialog(this);
    m_importNotice = notice;
    notice->setAttribute(Qt::WA_DeleteOnClose);
    notice->setWindowTitle(title);
    notice->setWindowModality(Qt::NonModal);
    notice->resize(440, 170);

    auto *layout = new QVBoxLayout(notice);
    layout->setContentsMargins(24, 20, 24, 16);
    layout->setSpacing(18);
    auto *textLabel = new QLabel(message, notice);
    textLabel->setWordWrap(true);
    textLabel->setAlignment(Qt::AlignCenter);
    textLabel->setStyleSheet(error
                                 ? QStringLiteral("QLabel { color: #b42318; font-size: 14pt; }")
                                 : QStringLiteral("QLabel { color: #263a52; font-size: 14pt; }"));
    layout->addWidget(textLabel, 1);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok, notice);
    connect(buttons, &QDialogButtonBox::accepted, notice, &QDialog::close);
    layout->addWidget(buttons, 0, Qt::AlignRight);

    notice->show();
    notice->raise();
    notice->activateWindow();
    qInfo() << "[import] notice shown:" << title << "visible:" << notice->isVisible();
}
