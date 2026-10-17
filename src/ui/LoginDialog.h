#ifndef LOGIN_DIALOG_H
#define LOGIN_DIALOG_H

#include <QDialog>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QComboBox>
#include "../network/TcpClientNet.h"

namespace Chat {

class LoginDialog : public QDialog {
    Q_OBJECT
public:
    explicit LoginDialog(TcpClientNet *net, QWidget *parent = nullptr);

    QString getHost() const;
    quint16 getPort() const;
    QString getUsername() const;
    int getAvatarId() const;

private slots:
    void onLoginClicked();
    void onConnected();
    void onConnectionError(const QString &err);
    void onLoginResponse(int code, const QString &msg, const QString &username, int avatar);

private:
    void initUi();
    void applyStyles();

    TcpClientNet *m_net = nullptr;

    QLineEdit *m_ipEdit = nullptr;
    QLineEdit *m_portEdit = nullptr;
    QLineEdit *m_userEdit = nullptr;
    QComboBox *m_avatarCombo = nullptr;
    QPushButton *m_loginBtn = nullptr;
    QLabel *m_tipLabel = nullptr;

    QString m_username;
    int m_avatarId = 1;
};

} // namespace Chat

#endif // LOGIN_DIALOG_H
