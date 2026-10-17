#include "BubbleDelegate.h"
#include <QPainterPath>
#include <QFontMetrics>
#include <algorithm>

namespace Chat {

BubbleDelegate::BubbleDelegate(QObject *parent)
    : QStyledItemDelegate(parent)
{
}

QColor BubbleDelegate::getAvatarColor(int avatarId) const {
    static const QColor colors[] = {
        QColor(64, 158, 255),  // 晨曦蓝
        QColor(103, 194, 58),  // 薄荷绿
        QColor(230, 162, 60),  // 暖橙
        QColor(245, 108, 108), // 珊瑚粉
        QColor(155, 89, 182),  // 优雅紫
        QColor(26, 188, 156)   // 松石绿
    };
    int idx = std::abs(avatarId) % 6;
    return colors[idx];
}

void BubbleDelegate::drawAvatar(QPainter *painter, const QRect &rect, const QString &name, int avatarId) const {
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);

    QColor bgColor = getAvatarColor(avatarId);
    painter->setBrush(bgColor);
    painter->setPen(Qt::NoPen);
    painter->drawEllipse(rect);

    painter->setPen(Qt::white);
    QFont f = painter->font();
    f.setBold(true);
    f.setPointSize(11);
    painter->setFont(f);

    QString initial = name.isEmpty() ? "?" : QString(name.at(0)).toUpper();
    painter->drawText(rect, Qt::AlignCenter, initial);

    painter->restore();
}

void BubbleDelegate::drawBubble(QPainter *painter, const QRect &rect, bool isSelf) const {
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);

    QPainterPath path;
    path.addRoundedRect(rect, 10, 10);

    if (isSelf) {
        // 自己发送的气泡：清爽护眼绿
        painter->setBrush(QColor("#95EC69"));
        painter->setPen(QColor("#88DA5F"));
    } else {
        // 他人发送的气泡：纯净雅白
        painter->setBrush(QColor("#FFFFFF"));
        painter->setPen(QColor("#E4E7ED"));
    }

    painter->drawPath(path);
    painter->restore();
}

void BubbleDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const {
    int roleInt = index.data(RoleType).toInt();
    auto role = static_cast<MessageRoleType>(roleInt);
    QString content = index.data(RoleContent).toString();
    QString timeStr = index.data(RoleTime).toString();
    QString sender = index.data(RoleSender).toString();
    int avatarId = index.data(RoleAvatar).toInt();

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);

    // 1. 系统消息 (居中胶囊)
    if (role == MessageRoleType::System) {
        QFont sysFont = option.font;
        sysFont.setPointSize(9);
        painter->setFont(sysFont);
        QFontMetrics fm(sysFont);

        QString sysText = QString("%1 %2").arg(content, timeStr);
        int textW = fm.horizontalAdvance(sysText);
        int pillW = textW + 20;
        int pillH = fm.height() + 6;
        int pillX = option.rect.left() + (option.rect.width() - pillW) / 2;
        int pillY = option.rect.top() + (option.rect.height() - pillH) / 2;

        QRect pillRect(pillX, pillY, pillW, pillH);
        painter->setBrush(QColor(220, 223, 230, 160));
        painter->setPen(Qt::NoPen);
        painter->drawRoundedRect(pillRect, pillH / 2, pillH / 2);

        painter->setPen(QColor("#606266"));
        painter->drawText(pillRect, Qt::AlignCenter, sysText);

        painter->restore();
        return;
    }

    int viewWidth = option.rect.width();
    int avatarSize = 36;
    int margin = 12;
    int padH = 12;
    int padV = 8;
    int maxBubbleWidth = std::max(120, static_cast<int>(viewWidth * 0.65));

    QFont textFont = option.font;
    textFont.setPointSize(10);
    QFontMetrics fm(textFont);

    QFont metaFont = option.font;
    metaFont.setPointSize(8);
    QFontMetrics metaFm(metaFont);

    // 计算文本实际所需矩形
    QRect textBound = fm.boundingRect(0, 0, maxBubbleWidth - padH * 2, 10000,
                                      Qt::TextWordWrap, content);
    int bubbleW = textBound.width() + padH * 2;
    int bubbleH = textBound.height() + padV * 2;

    bool isSelf = (role == MessageRoleType::Self);

    if (isSelf) {
        // --- 自己居右 ---
        // 1. 头像
        int avatarX = option.rect.right() - margin - avatarSize;
        int avatarY = option.rect.top() + margin;
        QRect avatarRect(avatarX, avatarY, avatarSize, avatarSize);
        drawAvatar(painter, avatarRect, sender, avatarId);

        // 2. 时间
        int timeW = metaFm.horizontalAdvance(timeStr);
        QRect timeRect(avatarX - margin - timeW, avatarY, timeW, metaFm.height());
        painter->setFont(metaFont);
        painter->setPen(QColor("#909399"));
        painter->drawText(timeRect, Qt::AlignRight | Qt::AlignVCenter, timeStr);

        // 3. 气泡
        int bubbleX = avatarX - margin - bubbleW;
        int bubbleY = avatarY + metaFm.height() + 4;
        QRect bubbleRect(bubbleX, bubbleY, bubbleW, bubbleH);
        drawBubble(painter, bubbleRect, true);

        // 4. 文字
        QRect textDrawRect = bubbleRect.adjusted(padH, padV, -padH, -padV);
        painter->setFont(textFont);
        painter->setPen(QColor("#1A1A1A"));
        painter->drawText(textDrawRect, Qt::TextWordWrap | Qt::AlignLeft | Qt::AlignVCenter, content);

    } else {
        // --- 他人居左 ---
        // 1. 头像
        int avatarX = option.rect.left() + margin;
        int avatarY = option.rect.top() + margin;
        QRect avatarRect(avatarX, avatarY, avatarSize, avatarSize);
        drawAvatar(painter, avatarRect, sender, avatarId);

        // 2. 昵称与时间
        QString metaText = QString("%1  %2").arg(sender, timeStr);
        int metaW = metaFm.horizontalAdvance(metaText);
        QRect metaRect(avatarX + avatarSize + margin, avatarY, metaW + 10, metaFm.height());
        painter->setFont(metaFont);
        painter->setPen(QColor("#606266"));
        painter->drawText(metaRect, Qt::AlignLeft | Qt::AlignVCenter, metaText);

        // 3. 气泡
        int bubbleX = avatarX + avatarSize + margin;
        int bubbleY = avatarY + metaFm.height() + 4;
        QRect bubbleRect(bubbleX, bubbleY, bubbleW, bubbleH);
        drawBubble(painter, bubbleRect, false);

        // 4. 文字
        QRect textDrawRect = bubbleRect.adjusted(padH, padV, -padH, -padV);
        painter->setFont(textFont);
        painter->setPen(QColor("#1A1A1A"));
        painter->drawText(textDrawRect, Qt::TextWordWrap | Qt::AlignLeft | Qt::AlignVCenter, content);
    }

    painter->restore();
}

QSize BubbleDelegate::sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const {
    int roleInt = index.data(RoleType).toInt();
    auto role = static_cast<MessageRoleType>(roleInt);

    if (role == MessageRoleType::System) {
        return QSize(option.rect.width(), 36);
    }

    QString content = index.data(RoleContent).toString();
    int viewWidth = option.rect.width() > 0 ? option.rect.width() : 500;
    int maxBubbleWidth = std::max(120, static_cast<int>(viewWidth * 0.65));

    QFont textFont = option.font;
    textFont.setPointSize(10);
    QFontMetrics fm(textFont);

    QFont metaFont = option.font;
    metaFont.setPointSize(8);
    QFontMetrics metaFm(metaFont);

    QRect textBound = fm.boundingRect(0, 0, maxBubbleWidth - 24, 10000,
                                      Qt::TextWordWrap, content);
    int bubbleH = textBound.height() + 16;
    int totalH = 12 + metaFm.height() + 4 + bubbleH + 12; // topMargin + meta + gap + bubble + bottomMargin

    return QSize(viewWidth, std::max(56, totalH));
}

} // namespace Chat
