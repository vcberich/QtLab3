#include "doctorview.h"
#include "ui_doctorview.h"
#include "idatabase.h"

#include <QSqlError>
#include <QSqlQueryModel>
#include <QHeaderView>

DoctorView::DoctorView(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::DoctorView)
    , model(nullptr)
{
    ui->setupUi(this);

    setupView();
}

DoctorView::~DoctorView()
{
    delete ui;
}

void DoctorView::setupView()
{
    // 用 QSqlQueryModel 跑一条自己写的查询：医生表和科室表连接，
    // 直接把科室名字显示出来（QSqlTableModel 只能对应单张表）
    model = new QSqlQueryModel(this);
    model->setQuery(QStringLiteral(
                        "SELECT d.EMPLOYEENO AS 工号, d.NAME AS 姓名, "
                        "IFNULL(p.NAME, '未分配') AS 科室 "
                        "FROM Doctor d LEFT JOIN Dpeartment p ON p.ID = d.DEPARTMENT_ID "
                        "ORDER BY d.EMPLOYEENO"),
                    IDatabase::instance()->database());

    if (model->lastError().isValid()) {
        ui->labelCount->setText(QStringLiteral("读取医生数据失败：%1").arg(model->lastError().text()));
        return;
    }

    ui->tableView->setModel(model);
    ui->tableView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    ui->tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableView->setAlternatingRowColors(true);
    ui->tableView->verticalHeader()->setVisible(false);
    ui->tableView->horizontalHeader()->setStretchLastSection(true);
    ui->tableView->setColumnWidth(0, 120);
    ui->tableView->setColumnWidth(1, 120);

    const int rows = model->rowCount();
    ui->labelCount->setText(
        rows == 0
            ? QStringLiteral("暂无医生数据（选做功能：可在 Navicat 里向 Doctor 表插入记录）")
            : QStringLiteral("共 %1 条记录").arg(rows));
}
