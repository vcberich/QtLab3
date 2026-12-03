#ifndef MASTERVIEW_H
#define MASTERVIEW_H

#include <QWidget>

#include "loginview.h"
#include "doctorview.h"
#include "departmentview.h"
#include "patientaddview.h"
#include "patientview.h"
#include "welcomeview.h"





QT_BEGIN_NAMESPACE
namespace Ui {
class MasterView;
}
QT_END_NAMESPACE

class MasterView : public QWidget
{
    Q_OBJECT

public:
    explicit MasterView(QWidget *parent = nullptr);
    ~MasterView() override;



public slots:
    void goLoginView();
    void goWelcomeView();
    void goDoctorView();
    void goDepartmentView();
    void goPatientEditView();
    void goPatientView();
    void goPerviousView();



private slots:
    void on_btBack_clicked();

    void on_stackedWidget_currentChanged(int arg1);

private:

    void pushWidgetToStackView(QWidget *widget);

    Ui::MasterView *ui;

    LoginView *loginView;
    welcomeView *welcomView;
    DoctorView *doctorView;
    DepartmentView *departmentView;
    patientAddView *patientEditVew;
    PatientView *patientView;



};
#endif // MASTERVIEW_H
