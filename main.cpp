#include <QApplication>
#include "widget.h"

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    a.setApplicationName("Qt TCP 现代化即时通讯客户端");

    Widget w;
    w.show();

    return a.exec();
}
