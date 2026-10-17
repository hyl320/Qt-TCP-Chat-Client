#include "widget.h"
#include "ui_widget.h"
#include <QKeyEvent>
#include <QMessageBox>
#include <QPushButton>

Widget::Widget(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Widget)
    , m_net(new Chat::TcpClientNet(this))
    , m_bubbleDelegate(new Chat::BubbleDelegate(this))
{
    ui->setupUi(this);

    // 1. 配置气泡代理
    ui->listViewMessages->setItemDelegate(m_bubbleDelegate);
    ui->listViewMessages->setModel(getOrCreateSessionModel("ALL"));

    // 2. 初始化网络连接事件
    connect(m_net, &Chat::TcpClientNet::sigConnected, this, &Widget::onConnected);
    connect(m_net, &Chat::TcpClientNet::sigDisconnected, this, &Widget::onDisconnected);
    connect(m_net, &Chat::TcpClientNet::sigErrorOccurred, this, &Widget::onConnectionError);
    connect(m_net, &Chat::TcpClientNet::sigLoginResponse, this, &Widget::onLoginResponse);
    connect(m_net, &Chat::TcpClientNet::sigChatMessageReceived, this, &Widget::onChatMessageReceived);
    connect(m_net, &Chat::TcpClientNet::sigUserListReceived, this, &Widget::onUserListReceived);
    connect(m_net, &Chat::TcpClientNet::sigUserJoined, this, &Widget::onUserJoined);
    connect(m_net, &Chat::TcpClientNet::sigUserLeft, this, &Widget::onUserLeft);

    // 3. 安装按键事件过滤器 (Enter 发送 / Shift+Enter 换行)
    ui->textEditsend->installEventFilter(this);

    connect(ui->textEditsend, &QTextEdit::textChanged, this, [this]() {
        int len = ui->textEditsend->toPlainText().length();
        ui->labelCharCount->setText(QString("%1/2000").arg(len));
    });

    // 4. 会话选择信号
    connect(ui->listWidgetSessions, &QListWidget::currentItemChanged,
            this, &Widget::onSessionSelected);

    // 5. 初始化公共大厅会话项
    auto *hallItem = new QListWidgetItem("📢 大厅公共群聊", ui->listWidgetSessions);
    hallItem->setData(Qt::UserRole, "ALL");
    ui->listWidgetSessions->setCurrentItem(hallItem);

    // 6. 快捷表情栏
    setupEmojiBar();
    updateHeaderTitle();
}

Widget::~Widget()
{
    for (auto &pair : m_sessionModels) {
        delete pair.second;
    }
    m_sessionModels.clear();
    delete ui;
}

void Widget::setupEmojiBar() {
    const QStringList emojis = {"😀", "😂", "👍", "🎉", "❤️", "🔥", "🚀", "👏", "😎", "🤝"};
    for (const QString &emoji : emojis) {
        auto *emojiBtn = new QPushButton(emoji, this);
        emojiBtn->setFixedSize(26, 26);
        emojiBtn->setCursor(Qt::PointingHandCursor);
        emojiBtn->setStyleSheet(
            "QPushButton { background: transparent; border: none; font-size: 14px; border-radius: 4px; }"
            "QPushButton:hover { background: #E4E7ED; }"
        );
        connect(emojiBtn, &QPushButton::clicked, this, [this, emoji]() {
            ui->textEditsend->insertPlainText(emoji);
            ui->textEditsend->setFocus();
        });
        ui->horizontalLayout_toolbar->insertWidget(ui->horizontalLayout_toolbar->count() - 2, emojiBtn);
    }
}

bool Widget::eventFilter(QObject *watched, QEvent *event) {
    if (watched == ui->textEditsend && event->type() == QEvent::KeyPress) {
        auto *keyEvent = static_cast<QKeyEvent*>(event);
        if (keyEvent->key() == Qt::Key_Return || keyEvent->key() == Qt::Key_Enter) {
            if (!(keyEvent->modifiers() & Qt::ShiftModifier)) {
                on_btnsend_clicked();
                return true;
            }
        }
    }
    return QWidget::eventFilter(watched, event);
}

QStandardItemModel* Widget::getOrCreateSessionModel(const QString &sessionKey) {
    auto it = m_sessionModels.find(sessionKey);
    if (it != m_sessionModels.end()) {
        return it->second;
    }
    auto *model = new QStandardItemModel(this);
    m_sessionModels[sessionKey] = model;
    return model;
}

void Widget::appendUiMessage(const QString &sessionKey, const Chat::UiChatMessage &msg) {
    auto *model = getOrCreateSessionModel(sessionKey);

    auto *item = new QStandardItem();
    item->setData(msg.sender, Chat::RoleSender);
    item->setData(msg.receiver, Chat::RoleReceiver);
    item->setData(msg.content, Chat::RoleContent);
    item->setData(msg.avatar_id, Chat::RoleAvatar);
    item->setData(msg.timeStr, Chat::RoleTime);
    item->setData(static_cast<int>(msg.role), Chat::RoleType);

    model->appendRow(item);

    if (m_currentSession == sessionKey) {
        ui->listViewMessages->scrollToBottom();
    }
}

void Widget::updateHeaderTitle() {
    if (m_currentSession == "ALL") {
        ui->labelChatTitle->setText(QString("📢 大厅公共群聊 (在线 %1 人)").arg(m_onlineUsers.size()));
    } else {
        ui->labelChatTitle->setText(QString("💬 与 %1 的私聊会话").arg(m_currentSession));
    }
}

void Widget::on_btnconnect_clicked() {
    QString ip = ui->lineEditip->text().trimmed();
    quint16 port = static_cast<quint16>(ui->lineEditport->text().toInt());
    QString user = ui->lineEditUser->text().trimmed();

    if (user.isEmpty()) {
        QMessageBox::warning(this, "提示", "请输入昵称！");
        return;
    }

    m_myUsername = user;
    ui->btnconnect->setEnabled(false);
    ui->btnconnect->setText("连接中...");

    m_net->connectToServer(ip, port);
}

void Widget::on_btnclose_clicked() {
    m_net->disconnectFromServer();
    ui->btnconnect->setEnabled(true);
    ui->btnconnect->setText("登录连接");
    ui->btnclose->setEnabled(false);
    ui->labelStatusDot->setText("🔴");
    ui->labelMyName->setText(QString("%1 (已断开)").arg(m_myUsername));
}

void Widget::on_btnsend_clicked() {
    QString text = ui->textEditsend->toPlainText().trimmed();
    if (text.isEmpty()) return;

    if (!m_net || !m_net->isConnected()) {
        QMessageBox::warning(this, "提示", "尚未连接到聊天服务器！");
        return;
    }

    m_net->sendChatMessage(m_myUsername, m_currentSession, text, m_myAvatarId);

    Chat::UiChatMessage uiMsg = Chat::UiChatMessage::makeSelf(m_myUsername, m_currentSession, text, m_myAvatarId);
    appendUiMessage(m_currentSession, uiMsg);

    ui->textEditsend->clear();
}

void Widget::on_btnClearHistory_clicked() {
    auto *model = getOrCreateSessionModel(m_currentSession);
    model->clear();
}

void Widget::onSessionSelected() {
    auto *current = ui->listWidgetSessions->currentItem();
    if (!current) return;

    QString target = current->data(Qt::UserRole).toString();
    if (target.isEmpty()) target = "ALL";
    m_currentSession = target;

    ui->listViewMessages->setModel(getOrCreateSessionModel(m_currentSession));
    ui->listViewMessages->scrollToBottom();
    updateHeaderTitle();
}

void Widget::onConnected() {
    ui->btnconnect->setEnabled(false);
    ui->btnconnect->setText("已连接");
    ui->btnclose->setEnabled(true);
    ui->labelStatusDot->setText("🟢");
    ui->labelMyName->setText(QString("%1 (在线)").arg(m_myUsername));

    appendUiMessage("ALL", Chat::UiChatMessage::makeSystem("连接服务器成功，正在登录..."));
    m_net->sendLogin(m_myUsername, m_myAvatarId);
}

void Widget::onDisconnected() {
    ui->btnconnect->setEnabled(true);
    ui->btnconnect->setText("登录连接");
    ui->btnclose->setEnabled(false);
    ui->labelStatusDot->setText("🔴");
    ui->labelMyName->setText(QString("%1 (连接断开)").arg(m_myUsername));

    appendUiMessage("ALL", Chat::UiChatMessage::makeSystem("与服务器的连接已断开。"));
}

void Widget::onConnectionError(const QString &err) {
    ui->btnconnect->setEnabled(true);
    ui->btnconnect->setText("登录连接");
    ui->labelStatusDot->setText("⚠️");
    appendUiMessage("ALL", Chat::UiChatMessage::makeSystem(QString("连接异常: %1").arg(err)));
}

void Widget::onLoginResponse(int code, const QString &msg, const QString &username, int avatar) {
    Q_UNUSED(avatar);
    if (code == 0) {
        m_myUsername = username;
        ui->labelMyName->setText(QString("%1 (在线)").arg(username));
        appendUiMessage("ALL", Chat::UiChatMessage::makeSystem(QString("欢迎进入聊天室，%1！").arg(username)));
    } else {
        QMessageBox::critical(this, "登录失败", msg);
        on_btnclose_clicked();
    }
}

void Widget::onChatMessageReceived(const Chat::ChatMessage &msg) {
    if (msg.sender == m_myUsername) return;

    Chat::UiChatMessage uiMsg = Chat::UiChatMessage::makeOther(msg.sender, msg.receiver, msg.content, msg.avatar_id, msg.timestamp);

    if (msg.receiver == "ALL" || msg.receiver.isEmpty()) {
        appendUiMessage("ALL", uiMsg);
    } else {
        appendUiMessage(msg.sender, uiMsg);
    }
}

void Widget::onUserListReceived(const std::vector<Chat::UserInfo> &users) {
    m_onlineUsers = users;
    ui->listWidgetSessions->clear();

    auto *hallItem = new QListWidgetItem(QString("📢 大厅公共群聊 (%1人)").arg(users.size()), ui->listWidgetSessions);
    hallItem->setData(Qt::UserRole, "ALL");

    for (const auto &user : users) {
        if (user.username == m_myUsername) continue;
        auto *item = new QListWidgetItem(QString("🟢 %1").arg(user.username), ui->listWidgetSessions);
        item->setData(Qt::UserRole, user.username);
    }

    for (int i = 0; i < ui->listWidgetSessions->count(); ++i) {
        if (ui->listWidgetSessions->item(i)->data(Qt::UserRole).toString() == m_currentSession) {
            ui->listWidgetSessions->setCurrentRow(i);
            break;
        }
    }
    updateHeaderTitle();
}

void Widget::onUserJoined(const QString &username, int avatar) {
    if (username == m_myUsername) return;

    bool exists = false;
    for (const auto &u : m_onlineUsers) {
        if (u.username == username) { exists = true; break; }
    }
    if (!exists) {
        m_onlineUsers.push_back({username, avatar});
    }

    auto *item = new QListWidgetItem(QString("🟢 %1").arg(username), ui->listWidgetSessions);
    item->setData(Qt::UserRole, username);

    updateHeaderTitle();
    appendUiMessage("ALL", Chat::UiChatMessage::makeSystem(QString("【%1】加入了聊天室").arg(username)));
}

void Widget::onUserLeft(const QString &username) {
    auto it = std::remove_if(m_onlineUsers.begin(), m_onlineUsers.end(),
                             [&](const Chat::UserInfo &u) { return u.username == username; });
    m_onlineUsers.erase(it, m_onlineUsers.end());

    for (int i = 0; i < ui->listWidgetSessions->count(); ++i) {
        if (ui->listWidgetSessions->item(i)->data(Qt::UserRole).toString() == username) {
            delete ui->listWidgetSessions->takeItem(i);
            break;
        }
    }

    updateHeaderTitle();
    appendUiMessage("ALL", Chat::UiChatMessage::makeSystem(QString("【%1】离开了聊天室").arg(username)));
}
