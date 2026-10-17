#ifndef CHAT_MAIN_WINDOW_H
#define CHAT_MAIN_WINDOW_H

#include <QMainWindow>
#include <QListView>
#include <QListWidget>
#include <QTextEdit>
#include <QLabel>
#include <QPushButton>
#include <QSplitter>
#include <QStandardItemModel>
#include <map>
#include "../network/TcpClientNet.h"
#include "BubbleDelegate.h"

namespace Chat {

class ChatMainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit ChatMainWindow(QWidget *parent = nullptr);
    ~ChatMainWindow() override;

    void setClientNet(TcpClientNet *net);
    void setLocalUser(const QString &username, int avatarId);

public slots:
    void onConnected();
    void onDisconnected();
    void onConnectionError(const QString &err);
    void onReconnecting(int attempt, int maxAttempts);
    void onLoginResponse(int code, const QString &msg, const QString &username, int avatar);
    void onChatMessageReceived(const Chat::ChatMessage &msg);
    void onUserListReceived(const std::vector<Chat::UserInfo> &users);
    void onUserJoined(const QString &username, int avatar);
    void onUserLeft(const QString &username);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private slots:
    void onSendClicked();
    void onSessionSelected(QListWidgetItem *current, QListWidgetItem *previous);
    void onClearHistoryClicked();

private:
    void initUi();
    void applyStyles();
    QStandardItemModel* getOrCreateSessionModel(const QString &sessionKey);
    void appendUiMessage(const QString &sessionKey, const UiChatMessage &msg);
    void updateHeaderTitle();
    void refreshUserListItem(const QString &name, int avatar, bool isOnline);

    TcpClientNet *m_net = nullptr;
    QString m_myUsername = "我";
    int m_myAvatarId = 1;
    QString m_currentSession = "ALL"; // "ALL" 或具体用户名

    // UI 控件
    QWidget *m_sidebarWidget = nullptr;
    QListWidget *m_sessionList = nullptr;
    QLabel *m_headerTitleLabel = nullptr;
    QLabel *m_statusDot = nullptr;
    QLabel *m_statusText = nullptr;
    QListView *m_messageView = nullptr;
    BubbleDelegate *m_bubbleDelegate = nullptr;
    QTextEdit *m_inputEdit = nullptr;
    QLabel *m_charCountLabel = nullptr;
    QPushButton *m_sendBtn = nullptr;

    // 会话消息存储 (sessionKey -> Model)
    std::map<QString, QStandardItemModel*> m_sessionModels;
    std::map<QString, int> m_unreadCounts;
    std::vector<UserInfo> m_onlineUsers;
};

} // namespace Chat

#endif // CHAT_MAIN_WINDOW_H
