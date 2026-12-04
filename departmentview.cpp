#include "departmentview.h"
#include "ui_departmentview.h"
#include "idatabase.h"

#include <QSqlError>
#include <QSqlQueryModel>
#include <QHeaderView>

DepartmentView::DepartmentView(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::DepartmentView)
    , model(nullptr)
{
    ui->setupUi(this);

    setupView();
}

DepartmentView::~DepartmentView()
{
    delete ui;
}

void DepartmentView::setupView()
{
    // 注意：数据库里这张表的名字就是 Dpeartment（建表时拼错了），这里按实际表名查
    model = new QSqlQueryModel(this);
    model->setQuery(QStringLiteral("SELECT ID AS 科室编号, NAME AS 科室名称 "
                                   "FROM Dpeartment ORDER BY ID"),
                    IDatabase::instance()->database());

    if (model->lastError().isValid()) {
        ui->labelCount->setText(QStringLiteral("读取科室数据失败：%1").arg(model->lastError().text()));
        return;
    }

    ui->tableView->setModel(model);
    ui->tableView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    ui->tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableView->setAlternatingRowColors(true);
    ui->tableView->verticalHeader()->setVisible(false);
    ui->tableView->horizontalHeader()->setStretchLastSection(true);
    ui->tableView->setColumnWidth(0, 140);

    const int rows = model->rowCount();
    ui->labelCount->setText(
        rows == 0
            ? QStringLiteral("暂无科室数据（选做功能：可在 Navicat 里向 Dpeartment 表插入记录）")
            : QStringLiteral("共 %1 条记录").arg(rows));
}
