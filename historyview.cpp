#include "historyview.h"
#include "ui_historyview.h"
#include "idatabase.h"

#include <QSqlError>
#include <QSqlQueryModel>
#include <QHeaderView>

HistoryView::HistoryView(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::HistoryView)
    , model(nullptr)
{
    ui->setupUi(this);

    setupView();
    reload();
}

HistoryView::~HistoryView()
{
    delete ui;
}

void HistoryView::setupView()
{
    model = new QSqlQueryModel(this);

    ui->tableView->setModel(model);
    ui->tableView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    ui->tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableView->setAlternatingRowColors(true);
    ui->tableView->verticalHeader()->setVisible(false);
    ui->tableView->horizontalHeader()->setStretchLastSection(true);
}

void HistoryView::reload()
{
    // History 和 User 连接，把 USER_ID 换成用户名显示；最新的排在最前面
    model->setQuery(QStringLiteral(
                        "SELECT h.TIMESTAMP AS 时间, "
                        "IFNULL(u.FULLNAME, IFNULL(h.USER_ID, '—')) AS 操作人, "
                        "h.EVENT AS 操作内容 "
                        "FROM History h LEFT JOIN User u ON u.ID = h.USER_ID "
                        "ORDER BY h.TIMESTAMP DESC, h.rowid DESC"),
                    IDatabase::instance()->database());

    if (model->lastError().isValid()) {
        ui->labelCount->setText(QStringLiteral("读取操作日志失败：%1").arg(model->lastError().text()));
        return;
    }

    ui->tableView->setColumnWidth(0, 150);
    ui->tableView->setColumnWidth(1, 110);

    const int rows = model->rowCount();
    ui->labelCount->setText(rows == 0 ? QStringLiteral("还没有操作记录")
                                      : QStringLiteral("共 %1 条操作记录").arg(rows));
}

void HistoryView::on_btRefresh_clicked()
{
    reload();
}
