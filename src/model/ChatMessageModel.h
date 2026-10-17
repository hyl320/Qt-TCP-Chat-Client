#ifndef CHAT_MESSAGE_MODEL_H
#define CHAT_MESSAGE_MODEL_H

#include <QString>
#include <QDateTime>

namespace Chat {

enum class MessageRoleType {
    Self = 0,
    Other = 1,
    System = 2
};

struct UiChatMessage {
    QString sender;
    QString receiver; // "ALL" 或指定接收者
    QString content;
    int avatar_id = 1;
    QString timeStr;
    MessageRoleType role = MessageRoleType::Other;

    static UiChatMessage makeSelf(const QString &sender, const QString &receiver, const QString &content, int avatar = 1) {
        UiChatMessage m;
        m.sender = sender;
        m.receiver = receiver;
        m.content = content;
        m.avatar_id = avatar;
        m.timeStr = QDateTime::currentDateTime().toString("hh:mm");
        m.role = MessageRoleType::Self;
        return m;
    }

    static UiChatMessage makeOther(const QString &sender, const QString &receiver, const QString &content, int avatar, quint64 ts = 0) {
        UiChatMessage m;
        m.sender = sender;
        m.receiver = receiver;
        m.content = content;
        m.avatar_id = avatar;
        if (ts > 0) {
            m.timeStr = QDateTime::fromMSecsSinceEpoch(ts).toString("hh:mm");
        } else {
            m.timeStr = QDateTime::currentDateTime().toString("hh:mm");
        }
        m.role = MessageRoleType::Other;
        return m;
    }

    static UiChatMessage makeSystem(const QString &content) {
        UiChatMessage m;
        m.content = content;
        m.timeStr = QDateTime::currentDateTime().toString("hh:mm");
        m.role = MessageRoleType::System;
        return m;
    }
};

enum ChatCustomRole {
    RoleSender = Qt::UserRole + 1,
    RoleReceiver,
    RoleContent,
    RoleAvatar,
    RoleTime,
    RoleType
};

} // namespace Chat

#endif // CHAT_MESSAGE_MODEL_H
