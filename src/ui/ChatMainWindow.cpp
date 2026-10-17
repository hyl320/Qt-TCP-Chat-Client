#include "ChatMainWindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSplitter>
#include <QKeyEvent>
#include <QScrollBar>
#include <QMessageBox>

namespace Chat {

ChatMainWindow::ChatMainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    initUi();
    applyStyles();
    setWindowTitle("Qt TCP 现代化聊天室");
    resize(980, 680);
    setMinimumSize(780, 520);
}

ChatMainWindow::~ChatMainWindow() {
    for (auto &pair : m_sessionModels) {
        delete pair.second;
    }
    m_sessionModels.clear();
}

void ChatMainWindow::setClientNet(TcpClientNet *net) {
    m_net = net;
    if (!m_net) return;

    connect(m_net, &TcpClientNet::sigConnected, this, &ChatMainWindow::onConnected);
    connect(m_net, &TcpClientNet::sigDisconnected, this, &ChatMainWindow::onDisconnected);
    connect(m_net, &TcpClientNet::sigErrorOccurred, this, &ChatMainWindow::onConnectionError);
    connect(m_net, &TcpClientNet::sigReconnecting, this, &ChatMainWindow::onReconnecting);
    connect(m_net, &TcpClientNet::sigLoginResponse, this, &ChatMainWindow::onLoginResponse);
    connect(m_net, &TcpClientNet::sigChatMessageReceived, this, &ChatMainWindow::onChatMessageReceived);
    connect(m_net, &TcpClientNet::sigUserListReceived, this, &ChatMainWindow::onUserListReceived);
    connect(m_net, &TcpClientNet::sigUserJoined, this, &ChatMainWindow::onUserJoined);
    connect(m_net, &TcpClientNet::sigUserLeft, this, &ChatMainWindow::onUserLeft);
}

void ChatMainWindow::setLocalUser(const QString &username, int avatarId) {
    m_myUsername = username;
    m_myAvatarId = avatarId;
    m_statusText->setText(QString("%1 (我)").arg(username));
    updateHeaderTitle();
}

void ChatMainWindow::initUi() {
    auto *centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);

    auto *rootLayout = new QHBoxLayout(centralWidget);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    auto *mainSplitter = new QSplitter(Qt::Horizontal, centralWidget);
    mainSplitter->setHandleWidth(1);

    // ================= 1. 左侧面板 (好友/群聊列表) =================
    m_sidebarWidget = new QWidget(mainSplitter);
    m_sidebarWidget->setMinimumWidth(220);
    m_sidebarWidget->setMaximumWidth(320);

    auto *sidebarLayout = new QVBoxLayout(m_sidebarWidget);
    sidebarLayout->setContentsMargins(12, 16, 12, 12);
    sidebarLayout->setSpacing(12);

    // 顶部我个人资料条
    auto *myProfileLayout = new QHBoxLayout();
    m_statusDot = new QLabel("🟢", m_sidebarWidget);
    m_statusText = new QLabel("正在连接...", m_sidebarWidget);
    m_statusText->setStyleSheet("font-weight: bold; font-size: 14px; color: #2C3E50;");
    myProfileLayout->addWidget(m_statusDot);
    myProfileLayout->addWidget(m_statusText);
    myProfileLayout->addStretch();
    sidebarLayout->addLayout(myProfileLayout);

    // 列表标题
    auto *listTitle = new QLabel("会话与成员", m_sidebarWidget);
    listTitle->setStyleSheet("font-size: 11px; color: #909399; font-weight: bold;");
    sidebarLayout->addWidget(listTitle);

    // 会话与在线成员列表
    m_sessionList = new QListWidget(m_sidebarWidget);
    m_sessionList->setFocusPolicy(Qt::NoFocus);
    sidebarLayout->addWidget(m_sessionList);

    connect(m_sessionList, &QListWidget::currentItemChanged,
            this, &ChatMainWindow::onSessionSelected);

    // 初始化公共大厅会话项
    auto *hallItem = new QListWidgetItem("📢 大厅公共群聊", m_sessionList);
    hallItem->setData(Qt::UserRole, "ALL");
    m_sessionList->setCurrentItem(hallItem);

    mainSplitter->addWidget(m_sidebarWidget);

    // ================= 2. 右侧面板 (消息区 + 输入区) =================
    auto *chatAreaWidget = new QWidget(mainSplitter);
    auto *chatAreaLayout = new QVBoxLayout(chatAreaWidget);
    chatAreaLayout->setContentsMargins(0, 0, 0, 0);
    chatAreaLayout->setSpacing(0);

    // 顶部导航信息栏
    auto *headerBar = new QWidget(chatAreaWidget);
    headerBar->setFixedHeight(56);
    headerBar->setObjectName("chatHeaderBar");
    auto *headerLayout = new QHBoxLayout(headerBar);
    headerLayout->setContentsMargins(20, 0, 20, 0);

    m_headerTitleLabel = new QLabel("📢 大厅公共群聊", headerBar);
    m_headerTitleLabel->setStyleSheet("font-size: 16px; font-weight: bold; color: #303133;");
    headerLayout->addWidget(m_headerTitleLabel);
    headerLayout->addStretch();

    auto *clearBtn = new QPushButton("清屏", headerBar);
    clearBtn->setCursor(Qt::PointingHandCursor);
    connect(clearBtn, &QPushButton::clicked, this, &ChatMainWindow::onClearHistoryClicked);
    headerLayout->addWidget(clearBtn);

    chatAreaLayout->addWidget(headerBar);

    // 聊天消息列表 (QListView + BubbleDelegate)
    m_messageView = new QListView(chatAreaWidget);
    m_bubbleDelegate = new BubbleDelegate(this);
    m_messageView->setItemDelegate(m_bubbleDelegate);
    m_messageView->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_messageView->setSelectionMode(QAbstractItemView::NoSelection);
    m_messageView->setFocusPolicy(Qt::NoFocus);
    m_messageView->setUniformItemSizes(false);
    m_messageView->setResizeMode(QListView::Adjust);

    // 绑定大厅群聊 Model
    m_messageView->setModel(getOrCreateSessionModel("ALL"));
    chatAreaLayout->addWidget(m_messageView, 1);

    // 分割线
    auto *splitLine = new QFrame(chatAreaWidget);
    splitLine->setFrameShape(QFrame::HLine);
    splitLine->setFrameShadow(QFrame::Plain);
    splitLine->setStyleSheet("color: #E4E7ED;");
    chatAreaLayout->addWidget(splitLine);

    // 输入面板容器
    auto *inputPanel = new QWidget(chatAreaWidget);
    inputPanel->setFixedHeight(160);
    auto *inputLayout = new QVBoxLayout(inputPanel);
    inputLayout->setContentsMargins(16, 10, 16, 12);
    inputLayout->setSpacing(8);

    // 快捷键提示条与快捷表情栏
    auto *toolbarLayout = new QHBoxLayout();
    toolbarLayout->setSpacing(4);

    const QStringList emojis = {"😀", "😂", "👍", "🎉", "❤️", "🔥", "🚀", "👏", "😎", "🤝"};
    for (const QString &emoji : emojis) {
        auto *emojiBtn = new QPushButton(emoji, inputPanel);
        emojiBtn->setFixedSize(26, 26);
        emojiBtn->setCursor(Qt::PointingHandCursor);
        emojiBtn->setStyleSheet("QPushButton { background: transparent; border: none; font-size: 14px; border-radius: 4px; } QPushButton:hover { background: #E4E7ED; }");
        connect(emojiBtn, &QPushButton::clicked, this, [this, emoji]() {
            m_inputEdit->insertPlainText(emoji);
            m_inputEdit->setFocus();
        });
        toolbarLayout->addWidget(emojiBtn);
    }

    toolbarLayout->addSpacing(8);
    auto *shortcutTip = new QLabel("(按 Enter 发送，Shift+Enter 换行)", inputPanel);
    shortcutTip->setStyleSheet("font-size: 11px; color: #A8ABB2;");
    toolbarLayout->addWidget(shortcutTip);
    toolbarLayout->addStretch();

    m_charCountLabel = new QLabel("0/2000", inputPanel);
    m_charCountLabel->setStyleSheet("font-size: 11px; color: #A8ABB2;");
    toolbarLayout->addWidget(m_charCountLabel);
    inputLayout->addLayout(toolbarLayout);

    // 文本输入框
    m_inputEdit = new QTextEdit(inputPanel);
    m_inputEdit->setPlaceholderText("请输入消息内容...");
    m_inputEdit->installEventFilter(this);
    inputLayout->addWidget(m_inputEdit);

    connect(m_inputEdit, &QTextEdit::textChanged, this, [this]() {
        int len = m_inputEdit->toPlainText().length();
        m_charCountLabel->setText(QString("%1/2000").arg(len));
    });

    // 底部发送按钮栏
    auto *btnLayout = new QHBoxLayout();
    btnLayout->addStretch();
    m_sendBtn = new QPushButton("发送 (Enter)", inputPanel);
    m_sendBtn->setCursor(Qt::PointingHandCursor);
    m_sendBtn->setFixedSize(110, 34);
    connect(m_sendBtn, &QPushButton::clicked, this, &ChatMainWindow::onSendClicked);
    btnLayout->addWidget(m_sendBtn);
    inputLayout->addLayout(btnLayout);

    chatAreaLayout->addWidget(inputPanel);

    mainSplitter->addWidget(chatAreaWidget);
    mainSplitter->setStretchFactor(0, 0);
    mainSplitter->setStretchFactor(1, 1);

    rootLayout->addWidget(mainSplitter);
}

void ChatMainWindow::applyStyles() {
    QString qss = R"(
        QMainWindow {
            background-color: #F5F7FA;
        }
        QWidget#chatHeaderBar {
            background-color: #FFFFFF;
            border-bottom: 1px solid #E4E7ED;
        }
        QListWidget {
            background-color: #FFFFFF;
            border: 1px solid #E4E7ED;
            border-radius: 8px;
            padding: 4px;
        }
        QListWidget::item {
            height: 44px;
            border-radius: 6px;
            padding-left: 8px;
            color: #303133;
            font-size: 13px;
        }
        QListWidget::item:hover {
            background-color: #F0F2F5;
        }
        QListWidget::item:selected {
            background-color: #E8F4FF;
            color: #409EFF;
            font-weight: bold;
        }
        QListView {
            background-color: #F5F7FA;
            border: none;
        }
        QTextEdit {
            background-color: #FFFFFF;
            border: 1px solid #DCDFE6;
            border-radius: 6px;
            font-size: 13px;
            padding: 6px;
            color: #303133;
        }
        QTextEdit:focus {
            border: 1px solid #409EFF;
        }
        QPushButton {
            background-color: #409EFF;
            color: #FFFFFF;
            border-radius: 6px;
            border: none;
            font-weight: bold;
            font-size: 13px;
        }
        QPushButton:hover {
            background-color: #66B1FF;
        }
        QPushButton:pressed {
            background-color: #3A8EE6;
        }
        QScrollBar:vertical {
            width: 6px;
            background: transparent;
        }
        QScrollBar::handle:vertical {
            background: #DCDFE6;
            border-radius: 3px;
        }
        QScrollBar::handle:vertical:hover {
            background: #C0C4CC;
        }
    )";
    setStyleSheet(qss);
}

bool ChatMainWindow::eventFilter(QObject *watched, QEvent *event) {
    if (watched == m_inputEdit && event->type() == QEvent::KeyPress) {
        auto *keyEvent = static_cast<QKeyEvent*>(event);
        if ((keyEvent->key() == Qt::Key_Return || keyEvent->key() == Qt::Key_Enter)) {
            if (!(keyEvent->modifiers() & Qt::ShiftModifier)) {
                onSendClicked();
                return true; // 拦截回车，执行发送
            }
        }
    }
    return QMainWindow::eventFilter(watched, event);
}

QStandardItemModel* ChatMainWindow::getOrCreateSessionModel(const QString &sessionKey) {
    auto it = m_sessionModels.find(sessionKey);
    if (it != m_sessionModels.end()) {
        return it->second;
    }
    auto *model = new QStandardItemModel(this);
    m_sessionModels[sessionKey] = model;
    return model;
}

void ChatMainWindow::appendUiMessage(const QString &sessionKey, const UiChatMessage &msg) {
    auto *model = getOrCreateSessionModel(sessionKey);

    auto *item = new QStandardItem();
    item->setData(msg.sender, RoleSender);
    item->setData(msg.receiver, RoleReceiver);
    item->setData(msg.content, RoleContent);
    item->setData(msg.avatar_id, RoleAvatar);
    item->setData(msg.timeStr, RoleTime);
    item->setData(static_cast<int>(msg.role), RoleType);

    model->appendRow(item);

    // 若当前正在查看该会话，自动滚动到底部
    if (m_currentSession == sessionKey) {
        m_messageView->scrollToBottom();
    }
}

void ChatMainWindow::updateHeaderTitle() {
    if (m_currentSession == "ALL") {
        m_headerTitleLabel->setText(QString("📢 大厅公共群聊 (在线 %1 人)").arg(m_onlineUsers.size()));
    } else {
        m_headerTitleLabel->setText(QString("💬 与 %1 的私聊会话").arg(m_currentSession));
    }
}

void ChatMainWindow::onSendClicked() {
    QString text = m_inputEdit->toPlainText().trimmed();
    if (text.isEmpty()) return;

    if (!m_net || !m_net->isConnected()) {
        QMessageBox::warning(this, "提示", "尚未连接到聊天服务器！");
        return;
    }

    // 发送网络包
    m_net->sendChatMessage(m_myUsername, m_currentSession, text, m_myAvatarId);

    // 本地即时上屏气泡
    UiChatMessage uiMsg = UiChatMessage::makeSelf(m_myUsername, m_currentSession, text, m_myAvatarId);
    appendUiMessage(m_currentSession, uiMsg);

    m_inputEdit->clear();
}

void ChatMainWindow::onSessionSelected(QListWidgetItem *current, QListWidgetItem *previous) {
    Q_UNUSED(previous);
    if (!current) return;

    QString target = current->data(Qt::UserRole).toString();
    if (target.isEmpty()) target = "ALL";
    m_currentSession = target;

    m_messageView->setModel(getOrCreateSessionModel(m_currentSession));
    m_messageView->scrollToBottom();
    updateHeaderTitle();
}

void ChatMainWindow::onClearHistoryClicked() {
    auto *model = getOrCreateSessionModel(m_currentSession);
    model->clear();
}

void ChatMainWindow::onConnected() {
    m_statusDot->setText("🟢");
    m_statusText->setText(QString("%1 (在线)").arg(m_myUsername));
    appendUiMessage("ALL", UiChatMessage::makeSystem("已成功连接至服务器！"));

    // 自动补登重连
    if (m_net && !m_myUsername.isEmpty()) {
        m_net->sendLogin(m_myUsername, m_myAvatarId);
    }
}

void ChatMainWindow::onDisconnected() {
    m_statusDot->setText("🔴");
    m_statusText->setText(QString("%1 (连接断开)").arg(m_myUsername));
    appendUiMessage("ALL", UiChatMessage::makeSystem("与服务器的连接已断开，正在尝试后台恢复..."));
}

void ChatMainWindow::onReconnecting(int attempt, int maxAttempts) {
    m_statusDot->setText("🟡");
    m_statusText->setText(QString("正在重新连接 (%1/%2)...").arg(attempt).arg(maxAttempts));
}

void ChatMainWindow::onConnectionError(const QString &err) {
    m_statusDot->setText("⚠️");
    appendUiMessage("ALL", UiChatMessage::makeSystem(QString("连接异常: %1").arg(err)));
}

void ChatMainWindow::onLoginResponse(int code, const QString &msg, const QString &username, int avatar) {
    if (code == 0) {
        setLocalUser(username, avatar);
        appendUiMessage("ALL", UiChatMessage::makeSystem(QString("欢迎进入聊天室，%1！").arg(username)));
    } else {
        QMessageBox::critical(this, "登录失败", msg);
    }
}

void ChatMainWindow::onChatMessageReceived(const Chat::ChatMessage &msg) {
    // 过滤掉自己发的回显（本地已即时上屏）
    if (msg.sender == m_myUsername) return;

    UiChatMessage uiMsg = UiChatMessage::makeOther(msg.sender, msg.receiver, msg.content, msg.avatar_id, msg.timestamp);

    if (msg.receiver == "ALL" || msg.receiver.isEmpty()) {
        appendUiMessage("ALL", uiMsg);
    } else {
        // 私聊：对方发给我的私聊，会话 key 为发送者
        appendUiMessage(msg.sender, uiMsg);
    }
}

void ChatMainWindow::onUserListReceived(const std::vector<Chat::UserInfo> &users) {
    m_onlineUsers = users;

    // 清空成员列表并重建（保留大厅项）
    m_sessionList->clear();

    auto *hallItem = new QListWidgetItem(QString("📢 大厅公共群聊 (%1人)").arg(users.size()), m_sessionList);
    hallItem->setData(Qt::UserRole, "ALL");

    for (const auto &user : users) {
        if (user.username == m_myUsername) continue; // 列表中跳过自己
        auto *item = new QListWidgetItem(QString("🟢 %1").arg(user.username), m_sessionList);
        item->setData(Qt::UserRole, user.username);
    }

    // 默认选中当前会话
    for (int i = 0; i < m_sessionList->count(); ++i) {
        if (m_sessionList->item(i)->data(Qt::UserRole).toString() == m_currentSession) {
            m_sessionList->setCurrentRow(i);
            break;
        }
    }
    updateHeaderTitle();
}

void ChatMainWindow::onUserJoined(const QString &username, int avatar) {
    if (username == m_myUsername) return;

    bool exists = false;
    for (const auto &u : m_onlineUsers) {
        if (u.username == username) { exists = true; break; }
    }
    if (!exists) {
        m_onlineUsers.push_back({username, avatar});
    }

    auto *item = new QListWidgetItem(QString("🟢 %1").arg(username), m_sessionList);
    item->setData(Qt::UserRole, username);

    updateHeaderTitle();
    appendUiMessage("ALL", UiChatMessage::makeSystem(QString("【%1】加入了聊天室").arg(username)));
}

void ChatMainWindow::onUserLeft(const QString &username) {
    auto it = std::remove_if(m_onlineUsers.begin(), m_onlineUsers.end(),
                             [&](const UserInfo &u) { return u.username == username; });
    m_onlineUsers.erase(it, m_onlineUsers.end());

    for (int i = 0; i < m_sessionList->count(); ++i) {
        if (m_sessionList->item(i)->data(Qt::UserRole).toString() == username) {
            delete m_sessionList->takeItem(i);
            break;
        }
    }

    updateHeaderTitle();
    appendUiMessage("ALL", UiChatMessage::makeSystem(QString("【%1】离开了聊天室").arg(username)));
}

} // namespace Chat
