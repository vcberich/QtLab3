#include "masterview.h"
#include "./ui_masterview.h"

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

    connect(loginView,SIGNAL(goDoctorView()),this,SLOT(goDoctorView()));
    connect(loginView,SIGNAL(goPatientView()),this,SLOT(goPatientView()));
    connect(loginView,SIGNAL(goDepartmentView()),this,SLOT(goDepartmentView()));

}

void MasterView::goWelcomeView()
{
    qDebug()<<"goLoginView()";
    welcomView = new welcomeView(this);

    ui->stackedWidget->addWidget(welcomView);
    int count = ui->stackedWidget->count();
    ui->stackedWidget->setCurrentIndex(count-1);
    ui->labelTitile->setText(welcomView->windowTitle());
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

void MasterView::goPatientEditView()
{
    qDebug()<<"goPatientEditView()";
    patientEditVew = new patientAddView(this);
    pushWidgetToStackView((patientEditVew));
}

void MasterView::goPatientView()
{
    qDebug()<<"WelcomView()";
    welcomView = new welcomeView(this);
    pushWidgetToStackView((welcomView));

    connect(patientView,SIGNAL(goPatientEditView()),this,SLOT(goPatientEditView()));

}

void MasterView::goPerviousView()
{
    int count = ui->stackedWidget->count();

    if(count>1){
        ui->stackedWidget->setCurrentIndex(count-2);
        ui->labelTitile->setText(ui->stackedWidget->currentWidget()->windowTitle());

        QWidget *wiget = ui->stackedWidget->widget(count-1);
        ui->stackedWidget->removeWidget(wiget);
        delete wiget;
    }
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
    int count = ui->stackedWidget->count();
    if(count>1)
        ui->btBack->setEnabled(true);
    else
        ui->btBack->setEnabled(false);


    QString title =ui->stackedWidget->currentWidget()->windowTitle();


    if(title=="欢迎"){
        ui->btLogout->setEnabled(true);
        ui->btBack->setEnabled(false);

    }else
        ui->btLogout->setEnabled(false);

}

