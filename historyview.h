#ifndef HISTORYVIEW_H
#define HISTORYVIEW_H

#include <QWidget>

class QSqlQueryModel;

namespace Ui {
class HistoryView;
}

// 用户操作记录（选做的第二项）：把 History 表和 User 表连接起来，
// 显示“谁、什么时候、做了什么”。
class HistoryView : public QWidget
{
    Q_OBJECT

public:
    explicit HistoryView(QWidget *parent = nullptr);
    ~HistoryView();

public slots:
    void reload();          // 重新查询并刷新列表

private slots:
    void on_btRefresh_clicked();

private:
    void setupView();

    Ui::HistoryView *ui;
    QSqlQueryModel *model;
};

#endif // HISTORYVIEW_H
