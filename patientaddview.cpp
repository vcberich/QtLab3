#include "patientaddview.h"
#include "ui_patientaddview.h"

patientAddView::patientAddView(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::patientAddView)
{
    ui->setupUi(this);
}

patientAddView::~patientAddView()
{
    delete ui;
}
