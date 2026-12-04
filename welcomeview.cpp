#include "welcomeview.h"
#include "ui_welcomeview.h"

welcomeView::welcomeView(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::welcomeView)
{
    ui->setupUi(this);
}

welcomeView::~welcomeView()
{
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

void welcomeView::on_pushButton_4_clicked()
{
    emit goHistoryView();
}
