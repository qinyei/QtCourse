#ifndef FORMDIALOG_H
#define FORMDIALOG_H

#include <QDialog>
#include <QList>
#include <QStringList>
#include <QVariantMap>

class QLabel;
class QWidget;

/**
 * 描述「一个字段在表单里怎么显示、怎么校验」。
 * 患者 / 医生 / 科室 三个表单共用同一套对话框实现，靠这张描述表驱动，
 * 避免为每张表重复写一遍 QFormLayout + 取值 + 校验代码。
 */
struct FieldSpec {
    enum Kind { Text, Int, Real, Date, Combo, ReadOnly };

    QString     column;          // 数据库列名 / QVariantMap 键
    QString     label;           // 表单左侧文字
    Kind        kind = Text;
    QStringList comboTexts;      // Combo：显示文本
    QStringList comboKeys;       // Combo：对应数据值（空则文本即值）
    bool        required = false;
    QString     placeholder;
    int         maxLength = 0;   // 0 = 不限制
    double      maxValue = 0;    // Real/Int 上限（0 = 不限制）
};

/**
 * 通用编辑对话框：负责「取值 + 校验 + 回传」，不含任何 SQL。
 */
class FormDialog : public QDialog
{
    Q_OBJECT
public:
    FormDialog(const QString &title, const QList<FieldSpec> &specs, QWidget *parent = nullptr);

    void setValues(const QVariantMap &values);   // 预填（修改时用）
    QVariantMap values() const;                  // 取值（键 = FieldSpec::column）

    void setHint(const QString &text);           // 顶部提示（红色）
    void setReadOnlyColumn(const QString &column, bool readOnly);

protected:
    void accept() override;                      // 校验通过才关闭

private:
    QWidget *createEditor(const FieldSpec &spec);

    QList<FieldSpec>            m_specs;
    QHash<QString, QWidget *>   m_editors;
    QLabel                     *m_hint = nullptr;
};

#endif // FORMDIALOG_H
