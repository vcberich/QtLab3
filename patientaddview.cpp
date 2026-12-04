#include "patientaddview.h"
#include "ui_patientaddview.h"
#include "idatabase.h"

#include <QDate>
#include <QDateTime>
#include <QMessageBox>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlRecord>
#include <QUuid>

namespace {
// Patient.SEX 用整数表示：1 = 男，0 = 女
constexpr int kSexMale   = 1;
constexpr int kSexFemale = 0;

// 数据库里时间统一用这个格式存成字符串
QString timestampNow()
{
    return QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"));
}
}

patientAddView::patientAddView(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::patientAddView)
{
    ui->setupUi(this);
    initForm();
}

patientAddView::~patientAddView()
{
    delete ui;
}

void patientAddView::initForm()
{
    // 性别下拉框：显示中文，实际存 1/0
    ui->comboBox->clear();
    ui->comboBox->addItem(QStringLiteral("男"), kSexMale);
    ui->comboBox->addItem(QStringLiteral("女"), kSexFemale);

    // 出生日期这个控件目前是 QSpinBox，只能填年份，先按年份处理
    ui->spinBox->setRange(1900, 2100);
    ui->spinBox->setValue(QDate::currentDate().year() - 30);

    ui->spinBox_2->setRange(0, 250);        // 身高 cm
    ui->spinBox_2->setValue(170);
    ui->spinBox_3->setRange(0, 300);        // 体重 kg
    ui->spinBox_3->setValue(60);

    // ID（uid）由程序生成，不允许手工修改
    ui->lineEdit->setReadOnly(true);
    ui->lineEdit->setToolTip(QStringLiteral("患者编号由系统自动生成"));
}

bool patientAddView::setPatientId(const QString &patientId)
{
    if (patientId.isEmpty()) {
        // ---------- 新增 ----------
        m_patientId.clear();

        // 自动生成 uid 填到 ID 框里
        ui->lineEdit->setText(QUuid::createUuid().toString(QUuid::WithoutBraces));
        this->setWindowTitle(QStringLiteral("新增患者"));

        ui->lineEdit_2->clear();
        ui->lineEdit_3->clear();
        ui->lineEdit_4->clear();
        ui->lineEdit_2->setFocus();
        return true;
    }

    // ---------- 修改 ----------
    if (!loadPatient(patientId))
        return false;

    m_patientId = patientId;
    this->setWindowTitle(QStringLiteral("修改患者信息"));
    return true;
}

bool patientAddView::loadPatient(const QString &patientId)
{
    QSqlQuery query(IDatabase::instance()->database());
    query.prepare(QStringLiteral(
        "SELECT ID, NAME, ID_CARD, SEX, DOB, HEIGHT, WEIGHT, MOBILEPHONE "
        "FROM Patient WHERE ID = :id"));
    query.bindValue(QStringLiteral(":id"), patientId);

    if (!query.exec()) {
        QMessageBox::critical(this, QStringLiteral("读取失败"), query.lastError().text());
        return false;
    }
    if (!query.next()) {
        QMessageBox::warning(this, QStringLiteral("读取失败"),
                             QStringLiteral("找不到 ID 为 %1 的患者").arg(patientId));
        return false;
    }

    const QSqlRecord rec = query.record();
    ui->lineEdit->setText(query.value(rec.indexOf(QStringLiteral("ID"))).toString());
    ui->lineEdit_2->setText(query.value(rec.indexOf(QStringLiteral("NAME"))).toString());
    ui->lineEdit_3->setText(query.value(rec.indexOf(QStringLiteral("ID_CARD"))).toString());

    const int sex = query.value(rec.indexOf(QStringLiteral("SEX"))).toInt();
    const int sexIndex = ui->comboBox->findData(sex);
    ui->comboBox->setCurrentIndex(sexIndex < 0 ? 0 : sexIndex);

    // DOB 存的可能是年份字符串，取前 4 位当年份用
    const QString dob = query.value(rec.indexOf(QStringLiteral("DOB"))).toString();
    bool ok = false;
    const int year = dob.left(4).toInt(&ok);
    if (ok)
        ui->spinBox->setValue(year);

    ui->spinBox_2->setValue(qRound(query.value(rec.indexOf(QStringLiteral("HEIGHT"))).toDouble()));
    ui->spinBox_3->setValue(qRound(query.value(rec.indexOf(QStringLiteral("WEIGHT"))).toDouble()));
    ui->lineEdit_4->setText(query.value(rec.indexOf(QStringLiteral("MOBILEPHONE"))).toString());

    return true;
}

bool patientAddView::validateInputs(QString *error) const
{
    const QString name   = ui->lineEdit_2->text().trimmed();
    const QString idCard = ui->lineEdit_3->text().trimmed();
    const QString phone  = ui->lineEdit_4->text().trimmed();

    // 必要字段不能为空
    if (name.isEmpty() || idCard.isEmpty() || phone.isEmpty()) {
        *error = QStringLiteral("姓名、身份证号、手机号都必须填写");
        return false;
    }

    // 身份证：18 位，前 17 位数字，最后一位可以是 X
    if (idCard.length() != 18) {
        *error = QStringLiteral("身份证号应为 18 位，当前 %1 位").arg(idCard.length());
        return false;
    }
    for (int i = 0; i < 17; ++i) {
        if (!idCard.at(i).isDigit()) {
            *error = QStringLiteral("身份证号前 17 位必须是数字");
            return false;
        }
    }
    const QChar last = idCard.at(17);
    if (!last.isDigit() && last.toUpper() != QChar('X')) {
        *error = QStringLiteral("身份证号最后一位必须是数字或字母 X");
        return false;
    }

    // 手机号：11 位数字
    if (phone.length() != 11) {
        *error = QStringLiteral("手机号应为 11 位，当前 %1 位").arg(phone.length());
        return false;
    }
    for (const QChar &c : phone) {
        if (!c.isDigit()) {
            *error = QStringLiteral("手机号只能是数字");
            return false;
        }
    }

    return true;
}

bool patientAddView::saveNewPatient()
{
    QString error;
    if (!validateInputs(&error)) {
        QMessageBox::warning(this, QStringLiteral("保存"), error);
        return false;
    }

    const QString name   = ui->lineEdit_2->text().trimmed();
    const QString idCard = ui->lineEdit_3->text().trimmed();
    const QString phone  = ui->lineEdit_4->text().trimmed();

    // 身份证号不允许重复
    QSqlQuery existed(IDatabase::instance()->database());
    existed.prepare(QStringLiteral("SELECT COUNT(*) FROM Patient WHERE ID_CARD = :card"));
    existed.bindValue(QStringLiteral(":card"), idCard);
    if (existed.exec() && existed.next() && existed.value(0).toInt() > 0) {
        QMessageBox::warning(this, QStringLiteral("保存"),
                             QStringLiteral("身份证号 %1 已存在，不能重复添加").arg(idCard));
        return false;
    }

    const int year = ui->spinBox->value();
    const QString uid = ui->lineEdit->text().trimmed();

    QSqlQuery query(IDatabase::instance()->database());
    query.prepare(QStringLiteral(
        "INSERT INTO Patient "
        "(ID, ID_CARD, NAME, SEX, DOB, HEIGHT, WEIGHT, MOBILEPHONE, AGE, CREATEDTIMESTAMP) "
        "VALUES (:id, :card, :name, :sex, :dob, :height, :weight, :phone, :age, :created)"));
    query.bindValue(QStringLiteral(":id"), uid);                                  // 自动生成的 uid
    query.bindValue(QStringLiteral(":card"), idCard);
    query.bindValue(QStringLiteral(":name"), name);
    query.bindValue(QStringLiteral(":sex"), ui->comboBox->currentData().toInt());
    query.bindValue(QStringLiteral(":dob"), QString::number(year));
    query.bindValue(QStringLiteral(":height"), ui->spinBox_2->value());
    query.bindValue(QStringLiteral(":weight"), ui->spinBox_3->value());
    query.bindValue(QStringLiteral(":phone"), phone);
    query.bindValue(QStringLiteral(":age"),
                    qMax(0, QDate::currentDate().year() - year));
    query.bindValue(QStringLiteral(":created"), timestampNow());                 // 创建时间

    if (!query.exec()) {
        QMessageBox::critical(this, QStringLiteral("保存失败"), query.lastError().text());
        return false;
    }

    ui->lineEdit->setText(uid);
    return true;
}

bool patientAddView::updatePatient()
{
    QString error;
    if (!validateInputs(&error)) {
        QMessageBox::warning(this, QStringLiteral("保存"), error);
        return false;
    }

    const QString name   = ui->lineEdit_2->text().trimmed();
    const QString idCard = ui->lineEdit_3->text().trimmed();
    const QString phone  = ui->lineEdit_4->text().trimmed();

    // 身份证号不能和其他患者重复
    QSqlQuery existed(IDatabase::instance()->database());
    existed.prepare(QStringLiteral(
        "SELECT COUNT(*) FROM Patient WHERE ID_CARD = :card AND ID <> :id"));
    existed.bindValue(QStringLiteral(":card"), idCard);
    existed.bindValue(QStringLiteral(":id"), m_patientId);
    if (existed.exec() && existed.next() && existed.value(0).toInt() > 0) {
        QMessageBox::warning(this, QStringLiteral("保存"),
                             QStringLiteral("身份证号 %1 已被其他患者使用").arg(idCard));
        return false;
    }

    const int year = ui->spinBox->value();

    // 修改时不动 ID 和 CREATEDTIMESTAMP
    QSqlQuery query(IDatabase::instance()->database());
    query.prepare(QStringLiteral(
        "UPDATE Patient SET NAME = :name, ID_CARD = :card, SEX = :sex, DOB = :dob, "
        "HEIGHT = :height, WEIGHT = :weight, MOBILEPHONE = :phone, AGE = :age "
        "WHERE ID = :id"));
    query.bindValue(QStringLiteral(":name"), name);
    query.bindValue(QStringLiteral(":card"), idCard);
    query.bindValue(QStringLiteral(":sex"), ui->comboBox->currentData().toInt());
    query.bindValue(QStringLiteral(":dob"), QString::number(year));
    query.bindValue(QStringLiteral(":height"), ui->spinBox_2->value());
    query.bindValue(QStringLiteral(":weight"), ui->spinBox_3->value());
    query.bindValue(QStringLiteral(":phone"), phone);
    query.bindValue(QStringLiteral(":age"), qMax(0, QDate::currentDate().year() - year));
    query.bindValue(QStringLiteral(":id"), m_patientId);

    if (!query.exec()) {
        QMessageBox::critical(this, QStringLiteral("保存失败"), query.lastError().text());
        return false;
    }
    return true;
}

void patientAddView::on_pushButton_clicked()
{
    const bool isNew = m_patientId.isEmpty();

    if (!(isNew ? saveNewPatient() : updatePatient()))
        return;

    QMessageBox::information(this, QStringLiteral("保存"),
                             isNew ? QStringLiteral("患者添加成功")
                                   : QStringLiteral("患者信息已更新"));
    emit saved();
}

void patientAddView::on_pushButton_2_clicked()
{
    emit cancelled();
}
