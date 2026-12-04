#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QJsonObject>
#include <QPointer>


class QDialog;
class QTimer;
class IndexPage;

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private:
    Ui::MainWindow *ui;
    QJsonObject m_config;
    QPointer<QDialog> m_helpDialog;
    QPointer<QDialog> m_settingDialog;
    QPointer<QDialog> m_importNotice;
    IndexPage *m_index = nullptr;
    QTimer *m_configSaveTimer = nullptr;
    bool m_configSaveWarningShown = false;
    void importConfigFromFile(const QString &filePath);
    void loadDefaultConfig();
    QString configFilePath() const;
    void scheduleConfigSave();
    bool saveConfigToFile(QString *error = nullptr);
    void showImportNotice(const QString &title, const QString &message, bool error);
};
#endif // MAINWINDOW_H
