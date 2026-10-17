#include "widget.h"
#include "ui_widget.h"
#include <QKeyEvent>
#include <QMessageBox>
#include <QPushButton>
#include <QEasingCurve>

Widget::Widget(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Widget)
    , m_net(new Chat::TcpClientNet(this))
    , m_bubbleDelegate(new Chat::BubbleDelegate(this))
{
    ui->setupUi(this);

    // 1. 配置气泡消息视图
    ui->listViewMessages->setItemDelegate(m_bubbleDelegate);
    ui->listViewMessages->setModel(getOrCreateSessionModel("ALL"));

    // 2. 初始化网络事件监听
    connect(m_net, &Chat::TcpClientNet::sigConnected, this, &Widget::onConnected);
    connect(m_net, &Chat::TcpClientNet::sigDisconnected, this, &Widget::onDisconnected);
    connect(m_net, &Chat::TcpClientNet::sigErrorOccurred, this, &Widget::onConnectionError);
    connect(m_net, &Chat::TcpClientNet::sigLoginResponse, this, &Widget::onLoginResponse);
    connect(m_net, &Chat::TcpClientNet::sigChatMessageReceived, this, &Widget::onChatMessageReceived);
    connect(m_net, &Chat::TcpClientNet::sigUserListReceived, this, &Widget::onUserListReceived);
    connect(m_net, &Chat::TcpClientNet::sigUserJoined, this, &Widget::onUserJoined);
    connect(m_net, &Chat::TcpClientNet::sigUserLeft, this, &Widget::onUserLeft);

    // 3. 安装回车发送按键监听
    ui->textEditsend->installEventFilter(this);

    connect(ui->textEditsend, &QTextEdit::textChanged, this, [this]() {
        int len = ui->textEditsend->toPlainText().length();
        ui->labelCharCount->setText(QString("%1/2000").arg(len));
    });

    // 4. 会话列表项选择切换
    connect(ui->listWidgetSessions, &QListWidget::currentItemChanged,
            this, &Widget::onSessionSelected);

    // 5. 初始化公共群聊大厅项
    auto *hallItem = new QListWidgetItem("📢 大厅公共群聊", ui->listWidgetSessions);
    hallItem->setData(Qt::UserRole, "ALL");
    ui->listWidgetSessions->setCurrentItem(hallItem);

    // 6. 配置常用 Emoji 快捷栏
    setupEmojiBar();
    updateHeaderTitle();

    // 7. 初始状态：未连接时抽屉展开，方便配置网络
    m_drawerOpen = true;
    setDrawerOpen(true, false);
}

Widget::~Widget()
{
    for (auto &pair : m_sessionModels) {
        delete pair.second;
    }
    m_sessionModels.clear();
    delete ui;
}

void Widget::setDrawerOpen(bool open, bool animated) {
    m_drawerOpen = open;

    if (animated) {
        auto *anim = new QPropertyAnimation(ui->drawerWidget, "maximumWidth", this);
        anim->setDuration(360);

        if (open) {
            ui->drawerWidget->setMinimumWidth(0);
            // 采用 OutBack 经典弹簧过冲回弹效果
            anim->setEasingCurve(QEasingCurve::OutBack);
            anim->setStartValue(ui->drawerWidget->width());
            anim->setEndValue(280);
            connect(anim, &QPropertyAnimation::finished, [this]() {
                if (m_drawerOpen) {
                    ui->drawerWidget->setMinimumWidth(280);
                }
            });
            ui->btnToggleDrawer->setText("⚙️ 收起配置 ❯");
        } else {
            ui->drawerWidget->setMinimumWidth(0);
            // 收起时快速滑出
            anim->setEasingCurve(QEasingCurve::InCubic);
            anim->setStartValue(ui->drawerWidget->width());
            anim->setEndValue(0);
            ui->btnToggleDrawer->setText("⚙️ 网络配置 ❮");
        }
        anim->start(QAbstractAnimation::DeleteWhenStopped);
    } else {
        ui->drawerWidget->setMinimumWidth(open ? 280 : 0);
        ui->drawerWidget->setMaximumWidth(open ? 280 : 0);
        ui->btnToggleDrawer->setText(open ? "⚙️ 收起配置 ❯" : "⚙️ 网络配置 ❮");
    }
}

void Widget::on_btnToggleDrawer_clicked() {
    setDrawerOpen(!m_drawerOpen, true);
}

void Widget::on_btnDrawerClose_clicked() {
    setDrawerOpen(false, true);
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
        QMessageBox::warning(this, "提示", "请输入聊天昵称！");
        return;
    }

    m_myUsername = user;
    m_myAvatarId = ui->comboBoxAvatar->currentIndex() + 1;

    ui->btnconnect->setEnabled(false);
    ui->btnconnect->setText("连接中...");
    ui->labelSubTitle->setText("正在建立 TCP 安全连接...");

    m_net->connectToServer(ip, port);
}

void Widget::on_btnclose_clicked() {
    m_net->disconnectFromServer();
    ui->btnconnect->setEnabled(true);
    ui->btnconnect->setText("登录连接服务器");
    ui->btnclose->setEnabled(false);
    ui->labelStatusDot->setText("🔴");
    ui->labelMyName->setText(QString("%1 (离线)").arg(m_myUsername));
    ui->labelSubTitle->setText("连接已断开，请在右侧重新连接");

    // 断开时弹簧拉开抽屉
    setDrawerOpen(true, true);
}

void Widget::on_btnsend_clicked() {
    QString text = ui->textEditsend->toPlainText().trimmed();
    if (text.isEmpty()) return;

    if (!m_net || !m_net->isConnected()) {
        QMessageBox::warning(this, "提示", "尚未连接到聊天服务器，请先在右侧抽屉中登录！");
        setDrawerOpen(true, true);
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
    ui->labelStatusDot->setText("🟢");
    ui->labelMyName->setText(QString("%1 (在线)").arg(m_myUsername));
    ui->labelSubTitle->setText("TCP 连接成功，正在验证身份...");

    appendUiMessage("ALL", Chat::UiChatMessage::makeSystem("连接服务器成功，正在登录..."));
    m_net->sendLogin(m_myUsername, m_myAvatarId);
}

void Widget::onDisconnected() {
    ui->btnconnect->setEnabled(true);
    ui->btnconnect->setText("登录连接服务器");
    ui->btnclose->setEnabled(false);
    ui->labelStatusDot->setText("🔴");
    ui->labelMyName->setText(QString("%1 (断开)").arg(m_myUsername));
    ui->labelSubTitle->setText("连接断开，正在后台尝试恢复...");

    appendUiMessage("ALL", Chat::UiChatMessage::makeSystem("与服务器的连接已断开。"));
}

void Widget::onConnectionError(const QString &err) {
    ui->btnconnect->setEnabled(true);
    ui->btnconnect->setText("登录连接服务器");
    ui->labelStatusDot->setText("⚠️");
    ui->labelSubTitle->setText(QString("连接异常: %1").arg(err));
    appendUiMessage("ALL", Chat::UiChatMessage::makeSystem(QString("连接异常: %1").arg(err)));

    // 异常时弹簧滑出抽屉提示用户
    setDrawerOpen(true, true);
}

void Widget::onLoginResponse(int code, const QString &msg, const QString &username, int avatar) {
    Q_UNUSED(avatar);
    if (code == 0) {
        m_myUsername = username;
        ui->btnconnect->setEnabled(false);
        ui->btnconnect->setText("已登录");
        ui->btnclose->setEnabled(true);

        ui->labelMyName->setText(QString("%1 (在线)").arg(username));
        ui->labelSubTitle->setText("🟢 在线服务正常 · 延迟 < 5ms");
        appendUiMessage("ALL", Chat::UiChatMessage::makeSystem(QString("欢迎进入聊天室，%1！").arg(username)));

        // 登录成功：弹簧动画自动收起右侧抽屉，聊天视野最大化！
        setDrawerOpen(false, true);
    } else {
        ui->btnconnect->setEnabled(true);
        ui->btnconnect->setText("登录连接服务器");
        QMessageBox::critical(this, "登录拒绝", msg);
        setDrawerOpen(true, true);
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
