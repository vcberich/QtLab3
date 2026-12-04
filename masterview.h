#ifndef MASTERVIEW_H
#define MASTERVIEW_H

#include <QWidget>

#include "loginview.h"
#include "doctorview.h"
#include "departmentview.h"
#include "patientaddview.h"
#include "patientview.h"
#include "welcomeview.h"
#include "historyview.h"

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
    void goPatientEditView(const QString &patientId);   // 空字符串表示新增患者
    void goPatientView();
    void goHistoryView();
    void goPerviousView();

private slots:
    void on_btBack_clicked();

    void on_stackedWidget_currentChanged(int arg1);

    void on_btLogout_clicked();

    void onPatientEditFinished();       // 编辑页保存/取消后回到列表

private:
    void pushWidgetToStackView(QWidget *widget);

    // 清空登录页之上的所有页面（注销时用）
    void clearPagesAboveLogin();

    // 页面被删除后，把指向它的成员指针置空，避免野指针
    void forgetPage(QWidget *page);

    Ui::MasterView *ui;

    LoginView *loginView = nullptr;
    welcomeView *welcomView = nullptr;
    DoctorView *doctorView = nullptr;
    DepartmentView *departmentView = nullptr;
    patientAddView *patientEditVew = nullptr;
    PatientView *patientView = nullptr;
    HistoryView *historyView = nullptr;
};

#endif // MASTERVIEW_H
