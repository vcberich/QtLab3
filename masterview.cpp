#include "masterview.h"
#include "./ui_masterview.h"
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
    qDebug()<<"goLoginView()";
    loginView = new LoginView(this);

    ui->stackedWidget->addWidget(loginView);
    int count = ui->stackedWidget->count();
    ui->stackedWidget->setCurrentIndex(count-1);
    ui->labelTitile->setText(loginView->windowTitle());

    // 登录成功后才进入欢迎页（LoginView 内部会去数据库校验用户名和密码）
    connect(loginView,SIGNAL(loginSuccess()),this,SLOT(goWelcomeView()));

}

void MasterView::goWelcomeView()
{
    qDebug()<<"goWelcomeView()";
    welcomView = new welcomeView(this);

    ui->stackedWidget->addWidget(welcomView);
    int count = ui->stackedWidget->count();
    ui->stackedWidget->setCurrentIndex(count-1);
    ui->labelTitile->setText(welcomView->windowTitle());

    // 欢迎页上的三个按钮分别进入科室管理、医生管理、患者管理
    connect(welcomView,SIGNAL(goDepartmentView()),this,SLOT(goDepartmentView()));
    connect(welcomView,SIGNAL(goDoctorView()),this,SLOT(goDoctorView()));
    connect(welcomView,SIGNAL(goPatientView()),this,SLOT(goPatientView()));
}


void MasterView::goDoctorView()
{
    qDebug()<<"goDoctorView()";
    doctorView = new DoctorView(this);
    pushWidgetToStackView((doctorView));

}

void MasterView::goDepartmentView()
{
    qDebug()<<"goDepartmentView()";
    departmentView = new DepartmentView(this);
    pushWidgetToStackView((departmentView));
}

void MasterView::goPatientEditView(const QString &patientId)
{
    qDebug()<<"goPatientEditView()"<<patientId;

    patientEditVew = new patientAddView(this);
    patientEditVew->setPatientId(patientId);   // 先定好标题与 uid，再入栈显示
    pushWidgetToStackView(patientEditVew);

    connect(patientEditVew,SIGNAL(saved()),this,SLOT(onPatientSaved()));
    connect(patientEditVew,SIGNAL(cancelled()),this,SLOT(goPerviousView()));
}

void MasterView::onPatientSaved()
{
    // 这个槽是由 patientEditVew 发出的，不能在里面直接把它删掉，延后到事件循环里执行
    QTimer::singleShot(0, this, [this]() {
        goPerviousView();              // 回到患者列表
        if (patientView)
            patientView->refresh();    // 让列表显示最新数据
    });
}

void MasterView::goPatientView()
{
    qDebug()<<"goPatientView()";
    patientView = new PatientView(this);
    pushWidgetToStackView(patientView);

    // 患者管理页里点“添加/修改”时，切换到患者信息编辑页
    connect(patientView,SIGNAL(goPatientEditView(QString)),this,SLOT(goPatientEditView(QString)));
}

void MasterView::goPerviousView()
{
    int count = ui->stackedWidget->count();

    if(count>1){
        ui->stackedWidget->setCurrentIndex(count-2);

        QWidget *wiget = ui->stackedWidget->widget(count-1);
        ui->stackedWidget->removeWidget(wiget);
        forgetPage(wiget);          // 先清成员指针，再删对象
        delete wiget;

        ui->labelTitile->setText(ui->stackedWidget->currentWidget()->windowTitle());
    }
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
}

void MasterView::pushWidgetToStackView(QWidget *widget)
{
    ui->stackedWidget->addWidget(widget);
    int count = ui->stackedWidget->count();
    ui->stackedWidget->setCurrentIndex(count-1);
    ui->labelTitile->setText(widget->windowTitle());
}

void MasterView::on_btBack_clicked()
{
    goPerviousView();
}


void MasterView::on_stackedWidget_currentChanged(int arg1)
{
    Q_UNUSED(arg1)

    // 增加/删除页面时 currentChanged 也会触发，此时可能没有当前页
    QWidget *current = ui->stackedWidget->currentWidget();
    if (!current)
        return;

    int count = ui->stackedWidget->count();
    ui->btBack->setEnabled(count > 1);

    QString title = current->windowTitle();

    if(title=="欢迎"){
        ui->btLogout->setEnabled(true);
        ui->btBack->setEnabled(false);
    }else
        ui->btLogout->setEnabled(false);
}


void MasterView::on_btLogout_clicked()
{
    // 注销：把欢迎页及其后面的页面全部清掉，回到登录页
    clearPagesAboveLogin();

    ui->stackedWidget->setCurrentWidget(loginView);
    ui->labelTitile->setText(loginView->windowTitle());
}

