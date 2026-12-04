#include "delegates.h"

#include <QComboBox>
#include <QDate>
#include <QDateEdit>
#include <QDebug>

// ============================================================ SexDelegate
SexDelegate::SexDelegate(QObject *parent)
    : QStyledItemDelegate(parent)
{
}

QWidget *SexDelegate::createEditor(QWidget *parent, const QStyleOptionViewItem &,
                                   const QModelIndex &) const
{
    QComboBox *box = new QComboBox(parent);
    box->addItem(QStringLiteral("男"));
    box->addItem(QStringLiteral("女"));
    return box;
}

void SexDelegate::setEditorData(QWidget *editor, const QModelIndex &index) const
{
    QComboBox *box = qobject_cast<QComboBox *>(editor);
    if (!box)
        return;
    // 模型提供的 EditRole 是 1/2（数据库原始值），不是显示用的「男/女」
    const int sex = index.data(Qt::EditRole).toInt();
    box->setCurrentIndex(sex == 2 ? 1 : 0);
}

void SexDelegate::setModelData(QWidget *editor, QAbstractItemModel *model,
                               const QModelIndex &index) const
{
    QComboBox *box = qobject_cast<QComboBox *>(editor);
    if (!box)
        return;
    // 写回时仍然存整数，保持与数据库字段类型一致
    model->setData(index, box->currentIndex() == 1 ? 2 : 1, Qt::EditRole);
}

void SexDelegate::updateEditorGeometry(QWidget *editor, const QStyleOptionViewItem &option,
                                       const QModelIndex &) const
{
    editor->setGeometry(option.rect);
}

// ============================================================ DateDelegate
DateDelegate::DateDelegate(QObject *parent)
    : QStyledItemDelegate(parent)
{
}

QWidget *DateDelegate::createEditor(QWidget *parent, const QStyleOptionViewItem &,
                                    const QModelIndex &) const
{
    QDateEdit *edit = new QDateEdit(parent);
    edit->setCalendarPopup(true);
    edit->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
    return edit;
}

void DateDelegate::setEditorData(QWidget *editor, const QModelIndex &index) const
{
    QDateEdit *edit = qobject_cast<QDateEdit *>(editor);
    if (!edit)
        return;
    const QString text = index.data(Qt::EditRole).toString();
    QDate d = QDate::fromString(text, QStringLiteral("yyyy-MM-dd"));
    if (!d.isValid())
        d = QDate(2000, 1, 1);
    edit->setDate(d);
}

void DateDelegate::setModelData(QWidget *editor, QAbstractItemModel *model,
                                const QModelIndex &index) const
{
    QDateEdit *edit = qobject_cast<QDateEdit *>(editor);
    if (!edit)
        return;
    model->setData(index, edit->date().toString(QStringLiteral("yyyy-MM-dd")), Qt::EditRole);
}

void DateDelegate::updateEditorGeometry(QWidget *editor, const QStyleOptionViewItem &option,
                                        const QModelIndex &) const
{
    editor->setGeometry(option.rect);
}
