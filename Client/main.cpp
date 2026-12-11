#include "clientwindow.h"

#include <QApplication>
#include <QFont>

int main(int argc, char *argv[])
{
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QCoreApplication::setAttribute(Qt::AA_UseHighDpiPixmaps);
#endif

    QApplication app(argc, argv);
    app.setApplicationName("ChatClient");
    app.setFont(QFont("Microsoft YaHei", 10));

    ClientWindow window;
    window.show();
    return app.exec();
}
