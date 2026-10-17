#include <QApplication>
#include "src/network/TcpClientNet.h"
#include "src/ui/LoginDialog.h"
#include "src/ui/ChatMainWindow.h"

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    a.setApplicationName("Qt TCP 现代化即时通讯客户端");

    // 全局网络驱动实例
    Chat::TcpClientNet net;

    // 弹出现代化登录配置弹窗
    Chat::LoginDialog login(&net);
    if (login.exec() == QDialog::Accepted) {
        Chat::ChatMainWindow mainWin;
        mainWin.setClientNet(&net);
        mainWin.setLocalUser(login.getUsername(), login.getAvatarId());
        mainWin.show();
        return a.exec();
    }

    return 0;
}
