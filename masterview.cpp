#include "masterview.h"
#include "./ui_masterview.h"
#include "idatabase.h"

#include <QTimer>

MasterView::MasterView(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::MasterView)
{
    ui->setupUi(this);

    goLoginView();
}

MasterView::~MasterView()
{
    delete ui;
}

void MasterView::goLoginView()
{
    loginView = new LoginView(this);
    pushWidgetToStackView(loginView);

    // 登录成功后才进入欢迎页（LoginView 内部会去数据库校验用户名和密码）
    connect(loginView,SIGNAL(loginSuccess()),this,SLOT(goWelcomeView()));
}

void MasterView::goWelcomeView()
{
    welcomView = new welcomeView(this);
    pushWidgetToStackView(welcomView);

    // 欢迎页上的四个按钮分别进入科室、医生、患者管理和操作日志
    connect(welcomView,SIGNAL(goDepartmentView()),this,SLOT(goDepartmentView()));
    connect(welcomView,SIGNAL(goDoctorView()),this,SLOT(goDoctorView()));
    connect(welcomView,SIGNAL(goPatientView()),this,SLOT(goPatientView()));
    connect(welcomView,SIGNAL(goHistoryView()),this,SLOT(goHistoryView()));
}

void MasterView::goDoctorView()
{
    doctorView = new DoctorView(this);
    pushWidgetToStackView(doctorView);
}

void MasterView::goDepartmentView()
{
    departmentView = new DepartmentView(this);
    pushWidgetToStackView(departmentView);
}

void MasterView::goPatientView()
{
    patientView = new PatientView(this);
    pushWidgetToStackView(patientView);

    // 患者管理页里点“添加/修改”时，切换到患者信息编辑页
    connect(patientView,SIGNAL(goPatientEditView(QString)),this,SLOT(goPatientEditView(QString)));
}

void MasterView::goHistoryView()
{
    historyView = new HistoryView(this);
    pushWidgetToStackView(historyView);
}

void MasterView::goPatientEditView(const QString &patientId)
{
    patientEditVew = new patientAddView(this);

    // 修改时如果这条记录读不出来（可能已被别人删掉），直接放弃打开编辑页
    if (!patientEditVew->setPatientId(patientId)) {
        delete patientEditVew;
        patientEditVew = nullptr;
        return;
    }

    pushWidgetToStackView(patientEditVew);

    connect(patientEditVew,SIGNAL(saved()),this,SLOT(onPatientEditFinished()));
    connect(patientEditVew,SIGNAL(cancelled()),this,SLOT(onPatientEditFinished()));
}

void MasterView::onPatientEditFinished()
{
    // 这个槽是由编辑页发来的，不能在这里同步把它删掉，延后到事件循环再执行
    QTimer::singleShot(0, this, [this]() {
        goPerviousView();               // 回到患者列表（会删掉编辑页）
        if (patientView)
            patientView->showAll();     // 清掉查询条件并刷新，保证能看到刚保存的记录
    });
}

void MasterView::goPerviousView()
{
    const int count = ui->stackedWidget->count();
    if (count <= 1)
        return;                         // 已经在登录页，没有上一页

    ui->stackedWidget->setCurrentIndex(count - 2);

    QWidget *page = ui->stackedWidget->widget(count - 1);
    ui->stackedWidget->removeWidget(page);
    forgetPage(page);                   // 先清成员指针，再删对象
    delete page;

    if (QWidget *current = ui->stackedWidget->currentWidget())
        ui->labelTitile->setText(current->windowTitle());
}

void MasterView::pushWidgetToStackView(QWidget *widget)
{
    ui->stackedWidget->addWidget(widget);
    ui->stackedWidget->setCurrentIndex(ui->stackedWidget->count() - 1);
    ui->labelTitile->setText(widget->windowTitle());
}

void MasterView::clearPagesAboveLogin()
{
    // 登录页始终是第 0 个页面，把它之上的页面逐个删掉
    while (ui->stackedWidget->count() > 1) {
        QWidget *page = ui->stackedWidget->widget(ui->stackedWidget->count() - 1);
        ui->stackedWidget->removeWidget(page);
        forgetPage(page);
        delete page;
    }
}

void MasterView::forgetPage(QWidget *page)
{
    if (page == welcomView)      welcomView = nullptr;
    if (page == doctorView)      doctorView = nullptr;
    if (page == departmentView)  departmentView = nullptr;
    if (page == patientEditVew)  patientEditVew = nullptr;
    if (page == patientView)     patientView = nullptr;
    if (page == historyView)     historyView = nullptr;
}

void MasterView::on_btBack_clicked()
{
    goPerviousView();
}

void MasterView::on_stackedWidget_currentChanged(int arg1)
{
    Q_UNUSED(arg1)

    // 增加/删除页面时也会触发，此时可能没有当前页
    QWidget *current = ui->stackedWidget->currentWidget();
    if (!current)
        return;

    // 欢迎页：不显示返回、可以注销；其他页面：可以返回、不能注销
    const bool onWelcome = (current == welcomView);
    ui->btBack->setEnabled(!onWelcome && ui->stackedWidget->count() > 1);
    ui->btLogout->setEnabled(onWelcome);
}

void MasterView::on_btLogout_clicked()
{
    // 记一条退出日志，再清掉当前登录人
    IDatabase::instance()->logEvent(QStringLiteral("退出系统"));
    IDatabase::instance()->clearCurrentUser();

    // 注销：把欢迎页及其后面的页面全部清掉，回到登录页
    clearPagesAboveLogin();

    ui->stackedWidget->setCurrentWidget(loginView);
    ui->labelTitile->setText(loginView->windowTitle());

    loginView->resetInputs();           // 清掉上次登录留下的账号密码
}
