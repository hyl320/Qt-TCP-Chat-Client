#ifndef BUBBLE_DELEGATE_H
#define BUBBLE_DELEGATE_H

#include <QStyledItemDelegate>
#include <QPainter>
#include "../model/ChatMessageModel.h"

namespace Chat {

class BubbleDelegate : public QStyledItemDelegate {
    Q_OBJECT
public:
    explicit BubbleDelegate(QObject *parent = nullptr);

    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override;
    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override;

private:
    void drawAvatar(QPainter *painter, const QRect &rect, const QString &name, int avatarId) const;
    void drawBubble(QPainter *painter, const QRect &rect, bool isSelf) const;
    QColor getAvatarColor(int avatarId) const;
};

} // namespace Chat

#endif // BUBBLE_DELEGATE_H
