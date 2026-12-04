#include "patientview.h"
#include "ui_patientview.h"
#include "idatabase.h"
#include "sexdelegate.h"

#include <QMessageBox>
#include <QSqlError>
#include <QSqlRecord>
#include <QSqlTableModel>
#include <QHeaderView>
#include <QItemSelectionModel>

#include <algorithm>
#include <functional>

PatientView::PatientView(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::PatientView)
    , model(nullptr)
{
    ui->setupUi(this);

    setupModel();
}

PatientView::~PatientView()
{
    delete ui;
}

void PatientView::setupModel()
{
    // 直接用数据库默认连接建模型：一个模型对应 Patient 整张表
    model = new QSqlTableModel(this, IDatabase::instance()->database());
    model->setTable(QStringLiteral("Patient"));
    model->setEditStrategy(QSqlTableModel::OnManualSubmit);

    // 表头换成中文，顺序与 Patient 表的字段顺序一致
    const QStringList headers = {
        QStringLiteral("编号"),   QStringLiteral("身份证号"), QStringLiteral("姓名"),
        QStringLiteral("性别"),   QStringLiteral("出生日期"), QStringLiteral("身高(cm)"),
        QStringLiteral("体重(kg)"), QStringLiteral("手机号"),   QStringLiteral("年龄"),
        QStringLiteral("创建时间")
    };
    for (int i = 0; i < headers.size(); ++i)
        model->setHeaderData(i, Qt::Horizontal, headers.at(i));

    if (!model->select())
        QMessageBox::critical(this, QStringLiteral("患者信息"),
                              QStringLiteral("读取患者数据失败：\n%1").arg(model->lastError().text()));

    ui->tableView->setModel(model);
    ui->tableView->setSelectionBehavior(QAbstractItemView::SelectRows);    // 整行选中
    ui->tableView->setSelectionMode(QAbstractItemView::ExtendedSelection); // 支持多选后一起删除
    ui->tableView->setEditTriggers(QAbstractItemView::NoEditTriggers);     // 列表页只读，修改走编辑页
    ui->tableView->setAlternatingRowColors(true);                          // 隔行变色，表格更好读
    ui->tableView->setSortingEnabled(true);                                // 点表头可以排序
    ui->tableView->verticalHeader()->setVisible(false);
    ui->tableView->horizontalHeader()->setStretchLastSection(true);
    ui->tableView->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);

    // 性别列用自定义代理：库里存 1/0，显示成“男/女”
    const int sexColumn = model->record().indexOf(QStringLiteral("SEX"));
    if (sexColumn >= 0)
        ui->tableView->setItemDelegateForColumn(sexColumn, new SexDelegate(this));

    // uid 和身份证号比较长，给宽一点
    ui->tableView->setColumnWidth(0, 210);   // 编号
    ui->tableView->setColumnWidth(1, 160);   // 身份证号
    ui->tableView->setColumnWidth(2, 80);    // 姓名
    ui->tableView->setColumnWidth(3, 56);    // 性别

    ui->textSearch->setPlaceholderText(QStringLiteral("按姓名 / 身份证号 / 手机号查询，留空显示全部"));
    ui->textSearch->setClearButtonEnabled(true);

    connect(ui->tableView->selectionModel(), &QItemSelectionModel::selectionChanged,
            this, &PatientView::updateButtonState);

    updateButtonState();
}

void PatientView::refresh()
{
    // 保持当前查询条件重新加载
    model->select();
    updateButtonState();
}

void PatientView::showAll()
{
    // 清空查询条件再加载：否则刚新增/修改的记录可能不符合当前过滤条件，
    // 用户会以为没保存成功
    ui->textSearch->clear();
    model->setFilter(QString());
    model->select();
    updateButtonState();
}

void PatientView::on_btSearch_clicked()
{
    const QString key = ui->textSearch->text().trimmed();

    if (key.isEmpty()) {
        model->setFilter(QString());        // 清空条件 → 显示全部
    } else {
        // 姓名、身份证号、手机号任意一项包含关键字就算匹配
        QString escaped = key;
        escaped.replace(QChar('\''), QStringLiteral("''"));   // 转义单引号，避免 SQL 语法错误
        model->setFilter(QStringLiteral("NAME LIKE '%%1%' OR ID_CARD LIKE '%%1%' "
                                        "OR MOBILEPHONE LIKE '%%1%'")
                             .arg(escaped));
    }

    if (!model->select()) {
        QMessageBox::critical(this, QStringLiteral("查询失败"), model->lastError().text());
        return;
    }

    updateButtonState();

    // 查询无结果时给出明确提示，界面保持为空表、按钮不可用
    if (model->rowCount() == 0) {
        const QString tip = key.isEmpty()
                                ? QStringLiteral("患者表里还没有任何记录")
                                : QStringLiteral("没有找到与“%1”匹配的患者").arg(key);
        QMessageBox::information(this, QStringLiteral("查询结果"), tip);
    }
}

void PatientView::on_textSearch_returnPressed()
{
    on_btSearch_clicked();
}

void PatientView::on_btAdd_clicked()
{
    emit goPatientEditView(QString());      // 空 ID → 编辑页按“新增”处理
}

void PatientView::on_btEdit_clicked()
{
    const QModelIndexList selected = ui->tableView->selectionModel()->selectedRows();
    if (selected.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("修改"),
                                 QStringLiteral("请先在表格里选中要修改的患者"));
        return;
    }

    const QString id = model->record(selected.first().row())
                           .value(QStringLiteral("ID")).toString();
    emit goPatientEditView(id);
}

void PatientView::on_btDelete_clicked()
{
    const QModelIndexList selected = ui->tableView->selectionModel()->selectedRows();
    if (selected.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("删除"),
                                 QStringLiteral("请先在表格里选中要删除的患者"));
        return;
    }

    // 把选中的姓名拼出来，让确认框能说清删的是谁
    QStringList names;
    for (const QModelIndex &index : selected)
        names << model->record(index.row()).value(QStringLiteral("NAME")).toString();

    const auto answer = QMessageBox::question(
        this, QStringLiteral("删除确认"),
        QStringLiteral("确定要删除选中的 %1 位患者吗？\n\n%2\n\n删除后不可恢复。")
            .arg(selected.size())
            .arg(names.join(QStringLiteral("、"))),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);

    if (answer != QMessageBox::Yes)
        return;

    // 从后往前删，避免删掉一行后后面的行号错位
    QList<int> rows;
    for (const QModelIndex &index : selected)
        rows << index.row();
    std::sort(rows.begin(), rows.end(), std::greater<int>());

    for (int row : rows)
        model->removeRow(row);

    if (!model->submitAll()) {
        QMessageBox::critical(this, QStringLiteral("删除失败"), model->lastError().text());
        model->revertAll();        // 模型里的改动撤回，保持和数据库一致
        refresh();
        return;
    }

    refresh();
    QMessageBox::information(this, QStringLiteral("删除"),
                             QStringLiteral("已删除 %1 位患者").arg(rows.size()));
}

void PatientView::updateButtonState()
{
    const QItemSelectionModel *selection = ui->tableView->selectionModel();
    const bool hasSelection = selection && selection->hasSelection();

    ui->btDelete->setEnabled(hasSelection);
    ui->btEdit->setEnabled(hasSelection);
}
