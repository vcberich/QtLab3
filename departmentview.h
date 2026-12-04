#ifndef DEPARTMENTVIEW_H
#define DEPARTMENTVIEW_H

#include <QWidget>

class QSqlQueryModel;

namespace Ui {
class DepartmentView;
}

class DepartmentView : public QWidget
{
    Q_OBJECT

public:
    explicit DepartmentView(QWidget *parent = nullptr);
    ~DepartmentView();

private:
    void setupView();

    Ui::DepartmentView *ui;
    QSqlQueryModel *model;
};

#endif // DEPARTMENTVIEW_H
