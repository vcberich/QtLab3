#ifndef PATIENTVIEW_H
#define PATIENTVIEW_H

#include <QWidget>

class QSqlTableModel;

namespace Ui {
class PatientView;
}

class PatientView : public QWidget
{
    Q_OBJECT

public:
    explicit PatientView(QWidget *parent = nullptr);
    ~PatientView();

    // 供外部（例如新增/修改保存之后）刷新列表
    void refresh();

private slots:
    void on_btSearch_clicked();

    void on_btDelete_clicked();

    void on_btAdd_clicked();              // 新增患者

    void on_btEdit_clicked();             // 修改选中的患者

    void on_textSearch_returnPressed();   // 输入框里按回车也能查询

    void updateButtonState();             // 没有选中行时禁用“删除/修改”

signals:
    // 空字符串表示新增，否则是选中患者的 ID
    void goPatientEditView(const QString &patientId);

private:
    void setupModel();                    // 建立模型并绑定到 tableView

    Ui::PatientView *ui;
    QSqlTableModel *model;
};

#endif // PATIENTVIEW_H
