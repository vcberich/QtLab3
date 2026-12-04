#ifndef PATIENTADDVIEW_H
#define PATIENTADDVIEW_H

#include <QWidget>

namespace Ui {
class patientAddView;
}

class patientAddView : public QWidget
{
    Q_OBJECT

public:
    explicit patientAddView(QWidget *parent = nullptr);
    ~patientAddView();

    // 传入患者 ID：为空表示新增（自动生成 uid），否则加载该患者做修改
    // 返回 false 表示这条记录读不出来，调用方不应打开本页
    bool setPatientId(const QString &patientId);

private slots:
    void on_pushButton_clicked();       // 保存

    void on_pushButton_2_clicked();     // 取消

signals:
    void saved();                        // 保存成功

    void cancelled();                    // 取消返回

private:
    void initForm();                     // 性别下拉、数值范围等初始化
    bool loadPatient(const QString &patientId);
    bool validateInputs(QString *error) const;   // 必填与格式检查
    bool saveNewPatient();               // 新增：生成 uid 与创建时间后插入
    bool updatePatient();                // 修改：只更新内容字段

    Ui::patientAddView *ui;
    QString m_patientId;                 // 正在编辑的患者 ID；为空表示新增
};

#endif // PATIENTADDVIEW_H
