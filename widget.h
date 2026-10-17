#ifndef WIDGET_H
#define WIDGET_H

#include <QWidget>
#include <QStandardItemModel>
#include <QPropertyAnimation>
#include <map>
#include <vector>
#include "src/network/TcpClientNet.h"
#include "src/ui/BubbleDelegate.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class Widget;
}
QT_END_NAMESPACE

class Widget : public QWidget
{
    Q_OBJECT

public:
    explicit Widget(QWidget *parent = nullptr);
    ~Widget() override;

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private slots:
    void on_btnconnect_clicked();
    void on_btnclose_clicked();
    void on_btnsend_clicked();
    void on_btnClearHistory_clicked();
    void on_btnToggleDrawer_clicked();
    void on_btnDrawerClose_clicked();
    void onSessionSelected();

    // 网络信号响应
    void onConnected();
    void onDisconnected();
    void onConnectionError(const QString &err);
    void onLoginResponse(int code, const QString &msg, const QString &username, int avatar);
    void onChatMessageReceived(const Chat::ChatMessage &msg);
    void onUserListReceived(const std::vector<Chat::UserInfo> &users);
    void onUserJoined(const QString &username, int avatar);
    void onUserLeft(const QString &username);

private:
    Ui::Widget *ui;
    Chat::TcpClientNet *m_net = nullptr;
    Chat::BubbleDelegate *m_bubbleDelegate = nullptr;

    QString m_myUsername = "极客";
    int m_myAvatarId = 1;
    QString m_currentSession = "ALL";

    // 抽屉弹簧动画状态
    bool m_drawerOpen = true;
    void setDrawerOpen(bool open, bool animated = true);

    std::map<QString, QStandardItemModel*> m_sessionModels;
    std::vector<Chat::UserInfo> m_onlineUsers;

    QStandardItemModel* getOrCreateSessionModel(const QString &sessionKey);
    void appendUiMessage(const QString &sessionKey, const Chat::UiChatMessage &msg);
    void updateHeaderTitle();
    void setupEmojiBar();
};

#endif // WIDGET_H
