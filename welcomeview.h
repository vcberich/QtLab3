#ifndef WELCOMEVIEW_H
#define WELCOMEVIEW_H

#include <QWidget>

namespace Ui {
class welcomeView;
}

class welcomeView : public QWidget
{
    Q_OBJECT

public:
    explicit welcomeView(QWidget *parent = nullptr);
    ~welcomeView();

private slots:
    void on_pushButton_clicked();

    void on_pushButton_2_clicked();

    void on_pushButton_3_clicked();

    void on_pushButton_4_clicked();

signals:
    void goDepartmentView();
    void goDoctorView();
    void goPatientView();
    void goHistoryView();

private:
    Ui::welcomeView *ui;
};

#endif // WELCOMEVIEW_H
