#include "Window.h"

int main(int argc, char **argv)
{
    auto paths = inputPaths(argc, argv);
    int count = 1;
    char *args[] = {argv[0], nullptr};
    QApplication app(count, args);
    app.setOrganizationName("qcwebp");
    app.setApplicationName("qcwebp");
    app.setApplicationVersion(QCWEBP_VERSION);
    app.setDesktopFileName("qcwebp");
    QIcon icon(":/data/256/qcwebp.png");
    for (int size : {16, 22, 24, 32})
        icon.addFile(":/data/qcwebp.svg", QSize(size, size));
    app.setWindowIcon(icon);
    Window window(paths);
    window.show();
    return app.exec();
}
