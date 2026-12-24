#include "appshell.h"
#include <QApplication>
#include <QIcon>
int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    QApplication::setApplicationName("Devena");
    QApplication::setWindowIcon(QIcon(":/devena.png"));   // icone des fenetres et de la barre des taches
    AppShell window;
    window.show();
    return app.exec();
}
