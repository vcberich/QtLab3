#include "welcomeview.h"
#include "ui_welcomeview.h"
#include <QDebug>

welcomeView::welcomeView(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::welcomeView)
{

    qDebug()<<"create WelcomView";
    ui->setupUi(this);
}

welcomeView::~welcomeView()
{
    qDebug()<<"create WelcomView";
    delete ui;
}

void welcomeView::on_pushButton_clicked()
{
    emit goDepartmentView();
}


void welcomeView::on_pushButton_2_clicked()
{
    emit goDoctorView();
}


void welcomeView::on_pushButton_3_clicked()
{
    emit goPatientView();
}

