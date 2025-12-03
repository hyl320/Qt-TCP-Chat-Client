#ifndef WIDGET_H
#define WIDGET_H

#include <QWidget>
#include<QTcpSocket>

QT_BEGIN_NAMESPACE
namespace Ui {
class Widget;
}
QT_END_NAMESPACE

class Widget : public QWidget
{
    Q_OBJECT

public:
    Widget(QWidget *parent = nullptr);
    ~Widget();

private slots:
    void on_btnconnect_clicked();
    void onreadready();

    void on_btnsend_clicked();

    void on_btnclose_clicked();

    void erorr_show(QAbstractSocket::SocketError Error);

    void ontimeout();

private:
    Ui::Widget *ui;
    QTcpSocket* client;
    QTimer *timer;
    void mInsertTextBycolor(Qt::GlobalColor color, QString text);
};
#endif // WIDGET_H
