#ifndef TCP_CLIENT_NET_H
#define TCP_CLIENT_NET_H

#include <QObject>
#include <QTcpSocket>
#include <QTimer>
#include <QByteArray>
#include <QString>
#include <QJsonObject>
#include <QJsonArray>
#include <vector>
#include "../protocol/ChatProtocol.h"

namespace Chat {

struct ChatMessage {
    QString sender;
    QString receiver; // "ALL" 或具体用户名
    QString content;
    int avatar_id = 1;
    quint64 timestamp = 0;
};

struct UserInfo {
    QString username;
    int avatar_id = 1;
};

class TcpClientNet : public QObject {
    Q_OBJECT
public:
    explicit TcpClientNet(QObject *parent = nullptr);
    ~TcpClientNet() override;

    void connectToServer(const QString &host, quint16 port);
    void disconnectFromServer();
    bool isConnected() const;

    // 协议发送接口
    void sendLogin(const QString &username, int avatar = 1);
    void sendChatMessage(const QString &sender, const QString &receiver, const QString &content, int avatar = 1);
    void sendHeartbeat();
    void sendQuit();

    void setAutoReconnect(bool enable);
    bool autoReconnect() const;

signals:
    void sigConnected();
    void sigDisconnected();
    void sigErrorOccurred(const QString &errorStr);
    void sigReconnecting(int attempt, int maxAttempts);

    void sigLoginResponse(int code, const QString &msg, const QString &username, int avatar);
    void sigChatMessageReceived(const Chat::ChatMessage &msg);
    void sigUserListReceived(const std::vector<Chat::UserInfo> &users);
    void sigUserJoined(const QString &username, int avatar);
    void sigUserLeft(const QString &username);
    void sigHeartbeatPong();

private slots:
    void onSocketConnected();
    void onSocketDisconnected();
    void onSocketReadyRead();
    void onSocketError(QAbstractSocket::SocketError socketError);
    void onHeartbeatTimeout();
    void onReconnectTimeout();

private:
    QTcpSocket *m_socket = nullptr;
    QByteArray m_recvBuffer;

    QTimer *m_heartbeatTimer = nullptr;
    QTimer *m_reconnectTimer = nullptr;
    QString m_lastHost;
    quint16 m_lastPort = 0;
    bool m_autoReconnect = true;
    int m_reconnectAttempts = 0;
    static constexpr int MAX_RECONNECT_ATTEMPTS = 10;

    void sendPacket(MsgType type, const QJsonObject &body);
    void dispatchPacket(const ParsedPacket &packet);
};

} // namespace Chat

#endif // TCP_CLIENT_NET_H
