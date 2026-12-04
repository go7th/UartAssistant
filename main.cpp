#include "mainwindow.h"

#include <QApplication>
#include <QFont>
#include <QIcon>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    a.setApplicationName(QStringLiteral("UartAssistant"));
    a.setWindowIcon(QIcon(QStringLiteral(":/icons/uart-assistant.png")));
    QFont appFont = a.font();
    appFont.setPointSize(14);
    a.setFont(appFont);
    MainWindow w;
    w.show();
    return QApplication::exec();
}
