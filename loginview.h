#ifndef LOGINVIEW_H
#define LOGINVIEW_H

#include <QWidget>

namespace Ui {
class LoginView;
}

class LoginView : public QWidget
{
    Q_OBJECT

public:
    explicit LoginView(QWidget *parent = nullptr);
    ~LoginView();

    // 注销回到登录页时，清掉上次输入的账号密码
    void resetInputs();

private slots:
    void on_btSignin_clicked();

signals:
    void loginSuccess();
    void loginFailed();

private:
    Ui::LoginView *ui;
};

#endif // LOGINVIEW_H
