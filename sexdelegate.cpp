#include "sexdelegate.h"

#include <QApplication>
#include <QComboBox>
#include <QStyle>

namespace {
constexpr int kMale   = 1;
constexpr int kFemale = 0;
}

SexDelegate::SexDelegate(QObject *parent)
    : QStyledItemDelegate(parent)
{
}

QString SexDelegate::sexText(int value)
{
    return value == kMale ? QStringLiteral("男") : QStringLiteral("女");
}

void SexDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option,
                        const QModelIndex &index) const
{
    QStyleOptionViewItem opt = option;
    initStyleOption(&opt, index);

    // 把 1/0 换成中文再交给样式去画（选中背景、网格线等都保持系统行为）
    opt.text = sexText(index.data().toInt());

    QApplication::style()->drawControl(QStyle::CE_ItemViewItem, &opt, painter);
}

QWidget *SexDelegate::createEditor(QWidget *parent, const QStyleOptionViewItem &,
                                   const QModelIndex &) const
{
    auto *box = new QComboBox(parent);
    box->addItem(QStringLiteral("女"), kFemale);
    box->addItem(QStringLiteral("男"), kMale);
    return box;
}

void SexDelegate::setEditorData(QWidget *editor, const QModelIndex &index) const
{
    auto *box = qobject_cast<QComboBox *>(editor);
    if (!box)
        return;

    const int value = index.data().toInt();
    const int i = box->findData(value);
    box->setCurrentIndex(i < 0 ? 0 : i);
}

void SexDelegate::setModelData(QWidget *editor, QAbstractItemModel *model,
                               const QModelIndex &index) const
{
    auto *box = qobject_cast<QComboBox *>(editor);
    if (!box)
        return;

    model->setData(index, box->currentData().toInt());
}
