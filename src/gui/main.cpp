#include "MainWindow.h"

#include <QApplication>

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    QApplication::setOrganizationName("W3XToW3D");
    QApplication::setApplicationName("W3XToW3D");

    gui::MainWindow win;
    win.show();

    // Any files passed on the command line are loaded immediately.
    QStringList files;
    for (int i = 1; i < argc; ++i)
        files << QString::fromLocal8Bit(argv[i]);
    if (!files.isEmpty())
        win.loadFiles(files);

    return app.exec();
}
