#include "formdialog.h"

#include <QComboBox>
#include <QDate>
#include <QDateEdit>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

FormDialog::FormDialog(const QString &title, const QList<FieldSpec> &specs, QWidget *parent)
    : QDialog(parent)
    , m_specs(specs)
{
    setWindowTitle(title);
    setMinimumWidth(440);

    QVBoxLayout *root = new QVBoxLayout(this);

    m_hint = new QLabel(this);
    m_hint->setStyleSheet(QStringLiteral("color:#c62828; font-weight:600;"));
    m_hint->setWordWrap(true);
    m_hint->hide();
    root->addWidget(m_hint);

    QFormLayout *form = new QFormLayout;
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    form->setHorizontalSpacing(14);
    form->setVerticalSpacing(10);

    for (const FieldSpec &spec : m_specs) {
        QWidget *editor = createEditor(spec);
        m_editors.insert(spec.column, editor);
        QString label = spec.label;
        if (spec.required)
            label += QStringLiteral(" <span style='color:#c62828'>*</span>");
        QLabel *lb = new QLabel(label, this);
        lb->setTextFormat(Qt::RichText);
        form->addRow(lb, editor);
    }
    root->addLayout(form);

    QDialogButtonBox *box = new QDialogButtonBox(this);
    QPushButton *ok = box->addButton(QStringLiteral("保存"), QDialogButtonBox::AcceptRole);
    QPushButton *cancel = box->addButton(QStringLiteral("取消"), QDialogButtonBox::RejectRole);
    ok->setDefault(true);
    connect(box, &QDialogButtonBox::accepted, this, &FormDialog::accept);
    connect(box, &QDialogButtonBox::rejected, this, &FormDialog::reject);
    root->addWidget(box);

    // 顶部提示 + 底部按钮之间留白
    setStyleSheet(QStringLiteral("QDialog{background:#fbfbfb;}"));
}

QWidget *FormDialog::createEditor(const FieldSpec &spec)
{
    switch (spec.kind) {
    case FieldSpec::Int: {
        QSpinBox *sb = new QSpinBox(this);
        sb->setRange(0, spec.maxValue > 0 ? int(spec.maxValue) : 999);
        sb->setSuffix(QString());
        return sb;
    }
    case FieldSpec::Real: {
        QDoubleSpinBox *sb = new QDoubleSpinBox(this);
        sb->setRange(0.0, spec.maxValue > 0 ? spec.maxValue : 999.0);
        sb->setDecimals(1);
        sb->setSingleStep(0.5);
        return sb;
    }
    case FieldSpec::Date: {
        QDateEdit *de = new QDateEdit(this);
        de->setCalendarPopup(true);
        de->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
        de->setDate(QDate(2000, 1, 1));
        return de;
    }
    case FieldSpec::Combo: {
        QComboBox *cb = new QComboBox(this);
        // 关键：把「数据值」作为 userData 一起加进去，否则修改时 findData() 找不到，
        // 下拉框会退回第一项（表现为「明明是女，打开对话框却显示男」）。
        for (int i = 0; i < spec.comboTexts.size(); ++i) {
            if (i < spec.comboKeys.size())
                cb->addItem(spec.comboTexts.at(i), spec.comboKeys.at(i));
            else
                cb->addItem(spec.comboTexts.at(i));
        }
        return cb;
    }
    case FieldSpec::ReadOnly: {
        QLineEdit *le = new QLineEdit(this);
        le->setReadOnly(true);
        le->setStyleSheet(QStringLiteral("background:#eeeeee;"));
        return le;
    }
    case FieldSpec::Text:
    default: {
        QLineEdit *le = new QLineEdit(this);
        le->setPlaceholderText(spec.placeholder);
        if (spec.maxLength > 0)
            le->setMaxLength(spec.maxLength);
        return le;
    }
    }
}

void FormDialog::setReadOnlyColumn(const QString &column, bool readOnly)
{
    QWidget *w = m_editors.value(column, nullptr);
    if (QLineEdit *le = qobject_cast<QLineEdit *>(w)) {
        le->setReadOnly(readOnly);
        if (readOnly)
            le->setStyleSheet(QStringLiteral("background:#eeeeee;"));
    }
}

void FormDialog::setValues(const QVariantMap &values)
{
    for (const FieldSpec &spec : m_specs) {
        QWidget *w = m_editors.value(spec.column, nullptr);
        if (!w)
            continue;
        const QVariant v = values.value(spec.column);

        switch (spec.kind) {
        case FieldSpec::Int:
            if (QSpinBox *sb = qobject_cast<QSpinBox *>(w))
                sb->setValue(v.toInt());
            break;
        case FieldSpec::Real:
            if (QDoubleSpinBox *sb = qobject_cast<QDoubleSpinBox *>(w))
                sb->setValue(v.toDouble());
            break;
        case FieldSpec::Date:
            if (QDateEdit *de = qobject_cast<QDateEdit *>(w)) {
                QDate d = QDate::fromString(v.toString(), QStringLiteral("yyyy-MM-dd"));
                if (!d.isValid())
                    d = QDate::fromString(v.toString(), QStringLiteral("yyyy/MM/dd"));
                if (d.isValid())
                    de->setDate(d);
            }
            break;
        case FieldSpec::Combo:
            if (QComboBox *cb = qobject_cast<QComboBox *>(w)) {
                const int idx = cb->findData(v);
                if (idx >= 0)
                    cb->setCurrentIndex(idx);
                else if (cb->findText(v.toString()) >= 0)
                    cb->setCurrentText(v.toString());
            }
            break;
        case FieldSpec::ReadOnly:
        case FieldSpec::Text:
        default:
            if (QLineEdit *le = qobject_cast<QLineEdit *>(w))
                le->setText(v.toString());
            break;
        }
    }
}

QVariantMap FormDialog::values() const
{
    QVariantMap out;
    for (const FieldSpec &spec : m_specs) {
        QWidget *w = m_editors.value(spec.column, nullptr);
        if (!w)
            continue;

        switch (spec.kind) {
        case FieldSpec::Int:
            out.insert(spec.column, qobject_cast<QSpinBox *>(w)->value());
            break;
        case FieldSpec::Real:
            out.insert(spec.column, qobject_cast<QDoubleSpinBox *>(w)->value());
            break;
        case FieldSpec::Date:
            out.insert(spec.column,
                       qobject_cast<QDateEdit *>(w)->date().toString(QStringLiteral("yyyy-MM-dd")));
            break;
        case FieldSpec::Combo: {
            QComboBox *cb = qobject_cast<QComboBox *>(w);
            if (!spec.comboKeys.isEmpty() && cb->currentIndex() < spec.comboKeys.size())
                out.insert(spec.column, spec.comboKeys.at(cb->currentIndex()));
            else
                out.insert(spec.column, cb->currentText());
            break;
        }
        case FieldSpec::ReadOnly:
        case FieldSpec::Text:
        default:
            out.insert(spec.column, qobject_cast<QLineEdit *>(w)->text().trimmed());
            break;
        }
    }
    return out;
}

void FormDialog::setHint(const QString &text)
{
    m_hint->setText(text);
    m_hint->setVisible(!text.isEmpty());
}

void FormDialog::accept()
{
    // 必填项统一校验（实验要求：新增记录应检查必要字段）
    QStringList missing;
    for (const FieldSpec &spec : m_specs) {
        if (!spec.required)
            continue;
        QWidget *w = m_editors.value(spec.column, nullptr);
        QString text;
        if (QLineEdit *le = qobject_cast<QLineEdit *>(w))
            text = le->text().trimmed();
        else if (QComboBox *cb = qobject_cast<QComboBox *>(w))
            text = cb->currentText().trimmed();
        if (text.isEmpty())
            missing << spec.label;
    }

    if (!missing.isEmpty()) {
        setHint(QStringLiteral("以下必填项不能为空：%1").arg(missing.join(QStringLiteral("、"))));
        return;
    }

    QDialog::accept();
}
