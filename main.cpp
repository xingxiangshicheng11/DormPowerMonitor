#include "ui/mainwindow.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    a.setOrganizationName(QStringLiteral("DormCourse"));
    a.setApplicationName(QStringLiteral("DormPowerMonitor"));

    MainWindow w;
    w.show();
    return a.exec();
}
