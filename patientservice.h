#ifndef PATIENTSERVICE_H
#define PATIENTSERVICE_H

#include <QString>
#include <QStringList>

// 一条患者记录（与 Patient 表字段对应，界面层只认这个结构，不碰 SQL）
struct PatientInfo
{
    QString id;          // 主键 uid，新增时由 PatientService::newUid() 生成
    QString idCard;
    QString name;
    int sex = 1;         // 1 = 男，0 = 女
    int birthYear = 2000;
    int height = 0;      // cm
    int weight = 0;      // kg
    QString phone;
    QString createdTimestamp;   // 只读，新增时自动写入

    int age() const;     // 按出生年份算年龄
};

// 患者数据访问层：所有写库操作都收在这里，界面层只调用方法。
// 这样“数据处理”和“界面展示”分开，符合 MVC 的分工。
class PatientService
{
public:
    static QString newUid();            // 生成一个患者 uid
    static QString now();               // 当前时间戳 yyyy-MM-dd HH:mm:ss

    static bool insert(PatientInfo &p, QString *error = nullptr);   // 成功后回填 p.id / p.createdTimestamp
    static bool update(const PatientInfo &p, QString *error = nullptr);
    static bool remove(const QStringList &ids, QString *error = nullptr);
    static bool load(const QString &id, PatientInfo *out, QString *error = nullptr);

    // 身份证号是否已被占用（exceptId 用于“修改”时排除自己）
    static bool idCardTaken(const QString &idCard, const QString &exceptId = QString(),
                            QString *error = nullptr);

    static bool isInputValid(const PatientInfo &p, QString *error);  // 必填与格式检查
};

#endif // PATIENTSERVICE_H
