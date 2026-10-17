#include "LoginDialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QRandomGenerator>

namespace Chat {

LoginDialog::LoginDialog(TcpClientNet *net, QWidget *parent)
    : QDialog(parent)
    , m_net(net)
{
    initUi();
    applyStyles();
    setWindowTitle("登录 - Qt TCP 聊天室");
    setFixedSize(360, 420);

    if (m_net) {
        connect(m_net, &TcpClientNet::sigConnected, this, &LoginDialog::onConnected);
        connect(m_net, &TcpClientNet::sigErrorOccurred, this, &LoginDialog::onConnectionError);
        connect(m_net, &TcpClientNet::sigLoginResponse, this, &LoginDialog::onLoginResponse);
    }
}

QString LoginDialog::getHost() const {
    return m_ipEdit->text().trimmed();
}

quint16 LoginDialog::getPort() const {
    return static_cast<quint16>(m_portEdit->text().toInt());
}

QString LoginDialog::getUsername() const {
    return m_username;
}

int LoginDialog::getAvatarId() const {
    return m_avatarId;
}

void LoginDialog::initUi() {
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(32, 28, 32, 24);
    layout->setSpacing(16);

    // 顶部 Logo / 标题
    auto *titleLabel = new QLabel("💬 TCP Chatroom", this);
    titleLabel->setStyleSheet("font-size: 20px; font-weight: bold; color: #2C3E50;");
    titleLabel->setAlignment(Qt::AlignCenter);
    layout->addWidget(titleLabel);

    auto *subLabel = new QLabel("市面级体验 · 高并发即时通讯客户端", this);
    subLabel->setStyleSheet("font-size: 11px; color: #909399;");
    subLabel->setAlignment(Qt::AlignCenter);
    layout->addWidget(subLabel);

    layout->addSpacing(8);

    // 表单
    auto *formLayout = new QFormLayout();
    formLayout->setSpacing(12);

    m_ipEdit = new QLineEdit("127.0.0.1", this);
    m_portEdit = new QLineEdit("8888", this);

    int randId = QRandomGenerator::global()->bounded(100, 999);
    m_userEdit = new QLineEdit(QString("极客_%1").arg(randId), this);
    m_userEdit->setPlaceholderText("请输入您的昵称");

    m_avatarCombo = new QComboBox(this);
    m_avatarCombo->addItem("🔵 晨曦蓝 (头像 1)", 1);
    m_avatarCombo->addItem("🟢 薄荷绿 (头像 2)", 2);
    m_avatarCombo->addItem("🟠 暖阳橙 (头像 3)", 3);
    m_avatarCombo->addItem("🔴 珊瑚粉 (头像 4)", 4);
    m_avatarCombo->addItem("🟣 优雅紫 (头像 5)", 5);
    m_avatarCombo->addItem("🟢 松石绿 (头像 6)", 6);

    formLayout->addRow("服务器 IP:", m_ipEdit);
    formLayout->addRow("端口号:", m_portEdit);
    formLayout->addRow("用户昵称:", m_userEdit);
    formLayout->addRow("个性头像:", m_avatarCombo);

    layout->addLayout(formLayout);

    // 状态提示
    m_tipLabel = new QLabel("", this);
    m_tipLabel->setStyleSheet("color: #F56C6C; font-size: 12px;");
    m_tipLabel->setAlignment(Qt::AlignCenter);
    layout->addWidget(m_tipLabel);

    layout->addStretch();

    // 登录按钮
    m_loginBtn = new QPushButton("进入聊天室", this);
    m_loginBtn->setFixedHeight(40);
    m_loginBtn->setCursor(Qt::PointingHandCursor);
    connect(m_loginBtn, &QPushButton::clicked, this, &LoginDialog::onLoginClicked);
    layout->addWidget(m_loginBtn);
}

void LoginDialog::applyStyles() {
    QString qss = R"(
        QDialog {
            background-color: #FFFFFF;
        }
        QLineEdit, QComboBox {
            height: 32px;
            border: 1px solid #DCDFE6;
            border-radius: 6px;
            padding-left: 8px;
            font-size: 13px;
            color: #303133;
            background-color: #FBFBFC;
        }
        QLineEdit:focus, QComboBox:focus {
            border: 1px solid #409EFF;
            background-color: #FFFFFF;
        }
        QPushButton {
            background-color: #409EFF;
            color: #FFFFFF;
            border-radius: 6px;
            border: none;
            font-size: 14px;
            font-weight: bold;
        }
        QPushButton:hover {
            background-color: #66B1FF;
        }
        QPushButton:pressed {
            background-color: #3A8EE6;
        }
        QPushButton:disabled {
            background-color: #A0CFFF;
        }
    )";
    setStyleSheet(qss);
}

void LoginDialog::onLoginClicked() {
    QString user = m_userEdit->text().trimmed();
    if (user.isEmpty()) {
        m_tipLabel->setText("请输入昵称！");
        return;
    }

    m_username = user;
    m_avatarId = m_avatarCombo->currentData().toInt();

    m_loginBtn->setEnabled(false);
    m_loginBtn->setText("正在连接服务器...");
    m_tipLabel->setStyleSheet("color: #409EFF; font-size: 12px;");
    m_tipLabel->setText("正在建立 TCP 连接...");

    if (m_net) {
        m_net->connectToServer(getHost(), getPort());
    }
}

void LoginDialog::onConnected() {
    m_tipLabel->setText("连接成功，正在验证身份...");
    if (m_net) {
        m_net->sendLogin(m_username, m_avatarId);
    }
}

void LoginDialog::onConnectionError(const QString &err) {
    m_loginBtn->setEnabled(true);
    m_loginBtn->setText("进入聊天室");
    m_tipLabel->setStyleSheet("color: #F56C6C; font-size: 12px;");
    m_tipLabel->setText(QString("连接失败: %1").arg(err));
}

void LoginDialog::onLoginResponse(int code, const QString &msg, const QString &username, int avatar) {
    m_loginBtn->setEnabled(true);
    m_loginBtn->setText("进入聊天室");

    if (code == 0) {
        m_username = username;
        m_avatarId = avatar;
        accept(); // 成功登录，关闭对话框并启动主窗口
    } else {
        m_tipLabel->setStyleSheet("color: #F56C6C; font-size: 12px;");
        m_tipLabel->setText(QString("登录拒绝: %1").arg(msg));
    }
}

} // namespace Chat
