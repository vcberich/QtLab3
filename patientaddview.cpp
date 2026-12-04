#include "patientaddview.h"
#include "ui_patientaddview.h"
#include "idatabase.h"

#include <QDate>
#include <QMessageBox>

namespace {
// Patient.SEX 用整数表示：1 = 男，0 = 女
constexpr int kSexMale   = 1;
constexpr int kSexFemale = 0;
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

        ui->lineEdit->setText(PatientService::newUid());   // 自动生成 uid
        this->setWindowTitle(QStringLiteral("新增患者"));

        ui->lineEdit_2->clear();
        ui->lineEdit_3->clear();
        ui->lineEdit_4->clear();
        ui->lineEdit_2->setFocus();
        return true;
    }

    // ---------- 修改 ----------
    PatientInfo info;
    QString error;
    if (!PatientService::load(patientId, &info, &error)) {
        QMessageBox::warning(this, QStringLiteral("读取失败"), error);
        return false;
    }

    m_patientId = patientId;
    showPatient(info);
    this->setWindowTitle(QStringLiteral("修改患者信息"));
    return true;
}

void patientAddView::showPatient(const PatientInfo &info)
{
    ui->lineEdit->setText(info.id);
    ui->lineEdit_2->setText(info.name);
    ui->lineEdit_3->setText(info.idCard);
    ui->lineEdit_4->setText(info.phone);

    const int sexIndex = ui->comboBox->findData(info.sex);
    ui->comboBox->setCurrentIndex(sexIndex < 0 ? 0 : sexIndex);

    ui->spinBox->setValue(info.birthYear);
    ui->spinBox_2->setValue(info.height);
    ui->spinBox_3->setValue(info.weight);
}

PatientInfo patientAddView::currentInput() const
{
    PatientInfo info;
    info.id        = ui->lineEdit->text().trimmed();
    info.name      = ui->lineEdit_2->text().trimmed();
    info.idCard    = ui->lineEdit_3->text().trimmed();
    info.phone     = ui->lineEdit_4->text().trimmed();
    info.sex       = ui->comboBox->currentData().toInt();
    info.birthYear = ui->spinBox->value();
    info.height    = ui->spinBox_2->value();
    info.weight    = ui->spinBox_3->value();
    return info;
}

void patientAddView::on_pushButton_clicked()
{
    const bool isNew = m_patientId.isEmpty();
    PatientInfo info = currentInput();
    QString error;

    if (!PatientService::isInputValid(info, &error)) {
        QMessageBox::warning(this, QStringLiteral("保存"), error);
        return;
    }

    // 身份证号不允许重复（修改时排除自己）
    error.clear();
    if (PatientService::idCardTaken(info.idCard, isNew ? QString() : m_patientId, &error)) {
        QMessageBox::warning(this, QStringLiteral("保存"),
                             QStringLiteral("身份证号 %1 已存在，不能重复添加").arg(info.idCard));
        return;
    }
    if (!error.isEmpty()) {
        QMessageBox::critical(this, QStringLiteral("保存失败"), error);
        return;
    }

    const bool ok = isNew ? PatientService::insert(info, &error)
                          : PatientService::update(info, &error);
    if (!ok) {
        QMessageBox::critical(this, QStringLiteral("保存失败"), error);
        return;
    }

    // 记一条操作日志
    IDatabase::instance()->logEvent(isNew
                                        ? QStringLiteral("新增患者：%1").arg(info.name)
                                        : QStringLiteral("修改患者：%1").arg(info.name));

    QMessageBox::information(this, QStringLiteral("保存"),
                             isNew ? QStringLiteral("患者添加成功")
                                   : QStringLiteral("患者信息已更新"));
    emit saved();
}

void patientAddView::on_pushButton_2_clicked()
{
    emit cancelled();
}
