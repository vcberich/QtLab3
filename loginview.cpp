#include "loginview.h"
#include "ui_loginview.h"
#include "idatabase.h"

#include <QMessageBox>

LoginView::LoginView(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::LoginView)
{
    ui->setupUi(this);
}

LoginView::~LoginView()
{
    delete ui;
}

void LoginView::resetInputs()
{
    ui->inputUserName->clear();
    ui->inputPassword->clear();
    ui->inputUserName->setFocus();
}

void LoginView::on_btSignin_clicked()
{
    const QString userName = ui->inputUserName->text().trimmed();
    const QString password = ui->inputPassword->text();

    if (userName.isEmpty() || password.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("登录"),
                             QStringLiteral("请先输入用户名和密码"));
        return;
    }

    IDatabase *db = IDatabase::instance();
    QString fullName;
    QString userId;

    if (db->checkUser(userName, password, &fullName, &userId)) {
        // 记住当前登录人，后面的操作日志要用
        db->setCurrentUser(userId, fullName);
        db->logEvent(QStringLiteral("登录系统"));
        emit loginSuccess();     // 交给 MasterView 切到欢迎页
        return;
    }

    // 区分“凭据不对”和“查询本身出错”两种情况
    if (!db->lastError().isEmpty()) {
        QMessageBox::critical(this, QStringLiteral("登录失败"),
                              QStringLiteral("查询用户时出错：\n%1").arg(db->lastError()));
    } else {
        QMessageBox::warning(this, QStringLiteral("登录失败"),
                             QStringLiteral("用户名或密码不正确"));
    }

    ui->inputPassword->clear();
    ui->inputPassword->setFocus();
    emit loginFailed();
}
