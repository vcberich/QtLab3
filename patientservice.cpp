#include "patientservice.h"
#include "idatabase.h"

#include <QDate>
#include <QDateTime>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlRecord>
#include <QUuid>

int PatientInfo::age() const
{
    const int a = QDate::currentDate().year() - birthYear;
    return a > 0 ? a : 0;
}

QString PatientService::newUid()
{
    // 直接用一个标准 GUID 当患者编号，保证唯一
    return QUuid::createUuid().toString(QUuid::WithoutBraces);
}

QString PatientService::now()
{
    return QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"));
}

bool PatientService::isInputValid(const PatientInfo &p, QString *error)
{
    if (p.name.trimmed().isEmpty() || p.idCard.trimmed().isEmpty() || p.phone.trimmed().isEmpty()) {
        *error = QStringLiteral("姓名、身份证号、手机号都必须填写");
        return false;
    }

    // 身份证：18 位，前 17 位数字，最后一位可以是 X
    if (p.idCard.length() != 18) {
        *error = QStringLiteral("身份证号应为 18 位，当前 %1 位").arg(p.idCard.length());
        return false;
    }
    for (int i = 0; i < 17; ++i) {
        if (!p.idCard.at(i).isDigit()) {
            *error = QStringLiteral("身份证号前 17 位必须是数字");
            return false;
        }
    }
    const QChar last = p.idCard.at(17);
    if (!last.isDigit() && last.toUpper() != QChar('X')) {
        *error = QStringLiteral("身份证号最后一位必须是数字或字母 X");
        return false;
    }

    // 手机号：11 位数字
    if (p.phone.length() != 11) {
        *error = QStringLiteral("手机号应为 11 位，当前 %1 位").arg(p.phone.length());
        return false;
    }
    for (const QChar &c : p.phone) {
        if (!c.isDigit()) {
            *error = QStringLiteral("手机号只能是数字");
            return false;
        }
    }

    return true;
}

bool PatientService::idCardTaken(const QString &idCard, const QString &exceptId, QString *error)
{
    QSqlQuery query(IDatabase::instance()->database());
    if (exceptId.isEmpty()) {
        query.prepare(QStringLiteral("SELECT COUNT(*) FROM Patient WHERE ID_CARD = :card"));
        query.bindValue(QStringLiteral(":card"), idCard);
    } else {
        query.prepare(QStringLiteral(
            "SELECT COUNT(*) FROM Patient WHERE ID_CARD = :card AND ID <> :id"));
        query.bindValue(QStringLiteral(":card"), idCard);
        query.bindValue(QStringLiteral(":id"), exceptId);
    }

    if (!query.exec()) {
        if (error)
            *error = query.lastError().text();
        return false;
    }
    return query.next() && query.value(0).toInt() > 0;
}

bool PatientService::insert(PatientInfo &p, QString *error)
{
    if (p.id.isEmpty())
        p.id = newUid();
    if (p.createdTimestamp.isEmpty())
        p.createdTimestamp = now();

    QSqlQuery query(IDatabase::instance()->database());
    query.prepare(QStringLiteral(
        "INSERT INTO Patient "
        "(ID, ID_CARD, NAME, SEX, DOB, HEIGHT, WEIGHT, MOBILEPHONE, AGE, CREATEDTIMESTAMP) "
        "VALUES (:id, :card, :name, :sex, :dob, :height, :weight, :phone, :age, :created)"));
    query.bindValue(QStringLiteral(":id"), p.id);
    query.bindValue(QStringLiteral(":card"), p.idCard);
    query.bindValue(QStringLiteral(":name"), p.name);
    query.bindValue(QStringLiteral(":sex"), p.sex);
    query.bindValue(QStringLiteral(":dob"), QString::number(p.birthYear));
    query.bindValue(QStringLiteral(":height"), p.height);
    query.bindValue(QStringLiteral(":weight"), p.weight);
    query.bindValue(QStringLiteral(":phone"), p.phone);
    query.bindValue(QStringLiteral(":age"), p.age());
    query.bindValue(QStringLiteral(":created"), p.createdTimestamp);

    if (!query.exec()) {
        if (error)
            *error = query.lastError().text();
        return false;
    }
    return true;
}

bool PatientService::update(const PatientInfo &p, QString *error)
{
    // 修改时不动 ID 和 CREATEDTIMESTAMP
    QSqlQuery query(IDatabase::instance()->database());
    query.prepare(QStringLiteral(
        "UPDATE Patient SET NAME = :name, ID_CARD = :card, SEX = :sex, DOB = :dob, "
        "HEIGHT = :height, WEIGHT = :weight, MOBILEPHONE = :phone, AGE = :age "
        "WHERE ID = :id"));
    query.bindValue(QStringLiteral(":name"), p.name);
    query.bindValue(QStringLiteral(":card"), p.idCard);
    query.bindValue(QStringLiteral(":sex"), p.sex);
    query.bindValue(QStringLiteral(":dob"), QString::number(p.birthYear));
    query.bindValue(QStringLiteral(":height"), p.height);
    query.bindValue(QStringLiteral(":weight"), p.weight);
    query.bindValue(QStringLiteral(":phone"), p.phone);
    query.bindValue(QStringLiteral(":age"), p.age());
    query.bindValue(QStringLiteral(":id"), p.id);

    if (!query.exec()) {
        if (error)
            *error = query.lastError().text();
        return false;
    }
    return true;
}

bool PatientService::remove(const QStringList &ids, QString *error)
{
    if (ids.isEmpty())
        return true;

    QSqlDatabase db = IDatabase::instance()->database();

    // 多条一起删，用事务保证要么全成功、要么全不动
    const bool inTransaction = db.transaction();

    QSqlQuery query(db);
    query.prepare(QStringLiteral("DELETE FROM Patient WHERE ID = :id"));

    for (const QString &id : ids) {
        query.bindValue(QStringLiteral(":id"), id);
        if (!query.exec()) {
            if (error)
                *error = query.lastError().text();
            if (inTransaction)
                db.rollback();
            return false;
        }
    }

    if (inTransaction && !db.commit()) {
        if (error)
            *error = db.lastError().text();
        db.rollback();
        return false;
    }
    return true;
}

bool PatientService::load(const QString &id, PatientInfo *out, QString *error)
{
    QSqlQuery query(IDatabase::instance()->database());
    query.prepare(QStringLiteral(
        "SELECT ID, ID_CARD, NAME, SEX, DOB, HEIGHT, WEIGHT, MOBILEPHONE, CREATEDTIMESTAMP "
        "FROM Patient WHERE ID = :id"));
    query.bindValue(QStringLiteral(":id"), id);

    if (!query.exec()) {
        if (error)
            *error = query.lastError().text();
        return false;
    }
    if (!query.next()) {
        if (error)
            *error = QStringLiteral("找不到该患者记录");
        return false;
    }

    const QSqlRecord rec = query.record();
    out->id      = query.value(rec.indexOf(QStringLiteral("ID"))).toString();
    out->idCard  = query.value(rec.indexOf(QStringLiteral("ID_CARD"))).toString();
    out->name    = query.value(rec.indexOf(QStringLiteral("NAME"))).toString();
    out->sex     = query.value(rec.indexOf(QStringLiteral("SEX"))).toInt();
    out->height  = qRound(query.value(rec.indexOf(QStringLiteral("HEIGHT"))).toDouble());
    out->weight  = qRound(query.value(rec.indexOf(QStringLiteral("WEIGHT"))).toDouble());
    out->phone   = query.value(rec.indexOf(QStringLiteral("MOBILEPHONE"))).toString();
    out->createdTimestamp = query.value(rec.indexOf(QStringLiteral("CREATEDTIMESTAMP"))).toString();

    // DOB 目前存的是年份字符串，取前 4 位
    bool ok = false;
    const int year = query.value(rec.indexOf(QStringLiteral("DOB"))).toString().left(4).toInt(&ok);
    if (ok)
        out->birthYear = year;

    return true;
}
