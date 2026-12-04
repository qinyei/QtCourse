#ifndef DELEGATES_H
#define DELEGATES_H

#include <QStyledItemDelegate>

/**
 * 自定义代理（Delegate）：实验要求「会使用自定义代理完成数据的编辑功能」。
 *
 * 表格里直接双击单元格时，由代理决定弹出什么编辑控件：
 *  - SexDelegate  -> 下拉框（数据库中存 1/2，界面选男/女）
 *  - DateDelegate -> 日期选择器（保证写入 yyyy-MM-dd，杜绝手工输入非法日期）
 */
class SexDelegate : public QStyledItemDelegate
{
    Q_OBJECT
public:
    explicit SexDelegate(QObject *parent = nullptr);

    QWidget *createEditor(QWidget *parent, const QStyleOptionViewItem &option,
                          const QModelIndex &index) const override;
    void setEditorData(QWidget *editor, const QModelIndex &index) const override;
    void setModelData(QWidget *editor, QAbstractItemModel *model,
                      const QModelIndex &index) const override;
    void updateEditorGeometry(QWidget *editor, const QStyleOptionViewItem &option,
                              const QModelIndex &index) const override;
};

class DateDelegate : public QStyledItemDelegate
{
    Q_OBJECT
public:
    explicit DateDelegate(QObject *parent = nullptr);

    QWidget *createEditor(QWidget *parent, const QStyleOptionViewItem &option,
                          const QModelIndex &index) const override;
    void setEditorData(QWidget *editor, const QModelIndex &index) const override;
    void setModelData(QWidget *editor, QAbstractItemModel *model,
                      const QModelIndex &index) const override;
    void updateEditorGeometry(QWidget *editor, const QStyleOptionViewItem &option,
                              const QModelIndex &index) const override;
};

#endif // DELEGATES_H
