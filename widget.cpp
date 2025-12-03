#include "widget.h"
#include "ui_widget.h"
#include<QDebug>
#include<QHostAddress>
#include<QNetworkProxy>
#include <QTimer>
Widget::Widget(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Widget)
{
    ui->setupUi(this);
    // this->setLayout(ui->verticalLayout);
    client = new QTcpSocket(this);
    client->setProxy(QNetworkProxy::NoProxy);
    connect(client,SIGNAL(readyRead()),this,SLOT(onreadready()));
    connect(client,&QTcpSocket::connected,this,[=](){
        this->setEnabled(true);
        timer->stop();
        ui->textEditrecv->append("连接成功\n");
        ui->lineEditip->setEnabled(false);
        ui->lineEditport->setEnabled(false);
        ui->btnconnect->setEnabled(false);
        ui->btnclose->setEnabled(true);
        ui->btnsend->setEnabled(true);
    });
    ui->lineEditip->setEnabled(true);
    ui->lineEditport->setEnabled(true);
    ui->btnconnect->setEnabled(true);
    ui->btnclose->setEnabled(false);
    ui->btnsend->setEnabled(false);

    connect(client,&QAbstractSocket::errorOccurred,this,&Widget::erorr_show);

}

Widget::~Widget()
{
    delete ui;
}

void Widget::on_btnconnect_clicked()
{
    // client->abort();
    //connectToHost(const QHostAddress &address, quint16 port, QIODevice::OpenMode openMode = ReadWrite)
    client->connectToHost(ui->lineEditip->text(),ui->lineEditport->text().toInt());

    timer = new QTimer(this);

    connect(timer,&QTimer::timeout,this,&Widget::ontimeout);
    timer->setSingleShot(true);
    timer->setInterval(4000);

    this->setEnabled(false);
    timer->start();
}



void Widget::onreadready()
{
    QByteArray readdata = client->readAll();
    QString msg = QString("服务器ip：%1 端口：port %2 : %3")
                      .arg(client->peerAddress().toString())
                      .arg(QString::number(client->peerPort()))
                      .arg(QString::fromUtf8(readdata));
    mInsertTextBycolor(Qt::black,msg);

    ui->textEditrecv->moveCursor(QTextCursor::End);
    ui->textEditrecv->ensureCursorVisible();

}


void Widget::on_btnsend_clicked()
{
    QByteArray writedatatmps = ui->textEditsend->toPlainText().toUtf8() ;
    QString writedata = QString(writedatatmps+"\r\n");
    client->write(writedata.toStdString().c_str());
    mInsertTextBycolor(Qt::red,writedata);
}


void Widget::on_btnclose_clicked()
{
    client->close();
    ui->textEditrecv->append("中止连接");
    ui->lineEditip->setEnabled(true);
    ui->lineEditport->setEnabled(true);
    ui->btnconnect->setEnabled(true);
    ui->btnclose->setEnabled(false);
    ui->btnsend->setEnabled(false);
}

void Widget::erorr_show(QAbstractSocket::SocketError Error)
{
    qDebug()<<"连接错误："<<Error;
    ui->textEditrecv->insertPlainText("连接出现问题"+client->errorString());
    this->setEnabled(true);
    on_btnclose_clicked();
}

void Widget::ontimeout()
{
    ui->textEditrecv->insertPlainText("连接超时");
    client->abort();
    this->setEnabled(true);
}

void Widget::mInsertTextBycolor(Qt::GlobalColor color,QString text)
{
    QTextCursor cursor = ui->textEditrecv->textCursor();
    QTextCharFormat format;

    format.setForeground(QBrush(QColor(color)));
    cursor.setCharFormat(format);
    cursor.insertText(text);
}

