#include <QApplication>
#include <QIcon>

#include "mainwindow.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("battery_client"));
    QApplication::setOrganizationName(QStringLiteral("SocialBattery"));

    MainWindow window;
    window.setWindowIcon(QIcon(QStringLiteral(":/icon.svg")));
    if (!window.isAuthenticated())
        return 0;
    window.show();
    return app.exec();
}