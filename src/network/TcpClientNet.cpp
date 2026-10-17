#include "TcpClientNet.h"
#include <QNetworkProxy>
#include <QTimer>
#include <QDebug>

namespace Chat {

TcpClientNet::TcpClientNet(QObject *parent)
    : QObject(parent)
    , m_socket(new QTcpSocket(this))
    , m_heartbeatTimer(new QTimer(this))
    , m_reconnectTimer(new QTimer(this))
{
    m_socket->setProxy(QNetworkProxy::NoProxy);

    connect(m_socket, &QTcpSocket::connected, this, &TcpClientNet::onSocketConnected);
    connect(m_socket, &QTcpSocket::disconnected, this, &TcpClientNet::onSocketDisconnected);
    connect(m_socket, &QTcpSocket::readyRead, this, &TcpClientNet::onSocketReadyRead);
    connect(m_socket, QOverload<QAbstractSocket::SocketError>::of(&QAbstractSocket::errorOccurred),
            this, &TcpClientNet::onSocketError);

    // 心跳定时器 (每 10 秒发送一次)
    m_heartbeatTimer->setInterval(10000);
    connect(m_heartbeatTimer, &QTimer::timeout, this, &TcpClientNet::onHeartbeatTimeout);

    // 重连定时器 (每 3 秒尝试一次)
    m_reconnectTimer->setInterval(3000);
    connect(m_reconnectTimer, &QTimer::timeout, this, &TcpClientNet::onReconnectTimeout);
}

TcpClientNet::~TcpClientNet() {
    m_autoReconnect = false;
    m_heartbeatTimer->stop();
    m_reconnectTimer->stop();
    disconnectFromServer();
}

void TcpClientNet::setAutoReconnect(bool enable) {
    m_autoReconnect = enable;
}

bool TcpClientNet::autoReconnect() const {
    return m_autoReconnect;
}

void TcpClientNet::connectToServer(const QString &host, quint16 port) {
    m_lastHost = host;
    m_lastPort = port;
    m_reconnectAttempts = 0;
    m_reconnectTimer->stop();

    if (m_socket->state() == QAbstractSocket::ConnectedState) {
        m_socket->disconnectFromHost();
    }
    m_recvBuffer.clear();
    m_socket->connectToHost(host, port);
}

void TcpClientNet::disconnectFromServer() {
    if (m_socket && m_socket->state() != QAbstractSocket::UnconnectedState) {
        sendQuit();
        m_socket->disconnectFromHost();
    }
}

bool TcpClientNet::isConnected() const {
    return m_socket && m_socket->state() == QAbstractSocket::ConnectedState;
}

void TcpClientNet::sendLogin(const QString &username, int avatar) {
    QJsonObject body;
    body["username"] = username;
    body["avatar"] = avatar;
    sendPacket(MsgType::LOGIN_REQ, body);
}

void TcpClientNet::sendChatMessage(const QString &sender, const QString &receiver, const QString &content, int avatar) {
    QJsonObject body;
    body["sender"] = sender;
    body["receiver"] = receiver;
    body["content"] = content;
    body["avatar"] = avatar;
    sendPacket(MsgType::CHAT, body);
}

void TcpClientNet::sendHeartbeat() {
    QJsonObject body;
    body["ping"] = 1;
    sendPacket(MsgType::HEARTBEAT, body);
}

void TcpClientNet::sendQuit() {
    QJsonObject body;
    body["quit"] = 1;
    sendPacket(MsgType::QUIT, body);
}

void TcpClientNet::sendPacket(MsgType type, const QJsonObject &body) {
    if (!isConnected()) return;
    QByteArray packet = ProtocolHelper::packMessage(type, body);
    m_socket->write(packet);
}

void TcpClientNet::onSocketConnected() {
    m_reconnectAttempts = 0;
    m_reconnectTimer->stop();
    m_heartbeatTimer->start();
    emit sigConnected();
}

void TcpClientNet::onSocketDisconnected() {
    m_heartbeatTimer->stop();
    m_recvBuffer.clear();
    emit sigDisconnected();

    if (m_autoReconnect && !m_lastHost.isEmpty() && m_lastPort > 0) {
        if (m_reconnectAttempts < MAX_RECONNECT_ATTEMPTS) {
            m_reconnectTimer->start();
        }
    }
}

void TcpClientNet::onHeartbeatTimeout() {
    if (isConnected()) {
        sendHeartbeat();
    }
}

void TcpClientNet::onReconnectTimeout() {
    if (isConnected()) {
        m_reconnectTimer->stop();
        return;
    }

    m_reconnectAttempts++;
    emit sigReconnecting(m_reconnectAttempts, MAX_RECONNECT_ATTEMPTS);
    qDebug() << "[ClientNet] Reconnecting attempt" << m_reconnectAttempts << "/" << MAX_RECONNECT_ATTEMPTS;

    m_socket->abort();
    m_socket->connectToHost(m_lastHost, m_lastPort);

    if (m_reconnectAttempts >= MAX_RECONNECT_ATTEMPTS) {
        m_reconnectTimer->stop();
        emit sigErrorOccurred("已达到最大重连次数，连接放弃。");
    }
}

void TcpClientNet::onSocketReadyRead() {
    m_recvBuffer.append(m_socket->readAll());
    std::vector<ParsedPacket> packets = ProtocolHelper::unpackMessages(m_recvBuffer);
    for (const auto &packet : packets) {
        dispatchPacket(packet);
    }
}

void TcpClientNet::onSocketError(QAbstractSocket::SocketError socketError) {
    Q_UNUSED(socketError);
    emit sigErrorOccurred(m_socket->errorString());
}

void TcpClientNet::dispatchPacket(const ParsedPacket &packet) {
    switch (packet.type) {
    case MsgType::LOGIN_RESP: {
        int code = packet.body.value("code").toInt();
        QString msg = packet.body.value("msg").toString();
        QString username = packet.body.value("username").toString();
        int avatar = packet.body.value("avatar").toInt(1);
        emit sigLoginResponse(code, msg, username, avatar);
        break;
    }
    case MsgType::CHAT: {
        ChatMessage msg;
        msg.sender = packet.body.value("sender").toString();
        msg.receiver = packet.body.value("receiver").toString();
        msg.content = packet.body.value("content").toString();
        msg.avatar_id = packet.body.value("avatar").toInt(1);
        msg.timestamp = packet.timestamp;
        emit sigChatMessageReceived(msg);
        break;
    }
    case MsgType::USER_LIST: {
        std::vector<UserInfo> users;
        QJsonArray arr = packet.body.value("users").toArray();
        for (const auto &val : arr) {
            QJsonObject uObj = val.toObject();
            UserInfo info;
            info.username = uObj.value("name").toString();
            info.avatar_id = uObj.value("avatar").toInt(1);
            users.push_back(info);
        }
        emit sigUserListReceived(users);
        break;
    }
    case MsgType::USER_JOIN: {
        QString username = packet.body.value("username").toString();
        int avatar = packet.body.value("avatar").toInt(1);
        emit sigUserJoined(username, avatar);
        break;
    }
    case MsgType::USER_LEAVE: {
        QString username = packet.body.value("username").toString();
        emit sigUserLeft(username);
        break;
    }
    case MsgType::HEARTBEAT:
        emit sigHeartbeatPong();
        break;
    default:
        break;
    }
}

} // namespace Chat
