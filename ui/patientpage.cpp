#include "patientpage.h"

#include "appinfo.h"
#include "formdialog.h"
#include "model/delegates.h"
#include "model/patientmodel.h"
#include "service/queryservice.h"

#include <QAbstractButton>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSqlError>
#include <QSqlRecord>
#include <QTableView>
#include <QVBoxLayout>

PatientPage::PatientPage(QWidget *parent)
    : QWidget(parent)
{
    buildUi();
    activate();
}

// ------------------------------------------------------------------ UI
void PatientPage::buildUi()
{
    setObjectName(QStringLiteral("patientPage"));

    QVBoxLayout *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // 顶部标题栏：返回 + 标题 + 开发者信息
    QWidget *header = new QWidget(this);
    header->setObjectName(QStringLiteral("pageHeader"));
    QHBoxLayout *hl = new QHBoxLayout(header);
    hl->setContentsMargins(10, 6, 10, 6);

    QPushButton *back = new QPushButton(QStringLiteral("‹ 返回"), header);
    back->setFlat(true);
    back->setCursor(Qt::PointingHandCursor);
    back->setStyleSheet(QStringLiteral("font-size:14px;color:#1f6feb;border:none;"));
    hl->addWidget(back);

    QLabel *title = new QLabel(QStringLiteral("患者管理"), header);
    title->setStyleSheet(QStringLiteral("font-size:15px;font-weight:600;"));
    hl->addWidget(title);
    hl->addStretch(1);

    QLabel *dev = new QLabel(AppInfo::banner(), header);
    dev->setStyleSheet(QStringLiteral("color:#8a97a6;font-size:12px;"));
    hl->addWidget(dev);
    root->addWidget(header);

    // 工具条
    QWidget *bar = new QWidget(this);
    QHBoxLayout *bl = new QHBoxLayout(bar);
    bl->setContentsMargins(10, 8, 10, 8);
    bl->setSpacing(8);

    m_searchEdit = new QLineEdit(bar);
    m_searchEdit->setPlaceholderText(QStringLiteral("输入姓名 / 身份证号 / 手机号 / 编号 后回车"));
    m_searchEdit->setClearButtonEnabled(true);
    m_searchEdit->setMinimumWidth(280);
    bl->addWidget(m_searchEdit);

    QPushButton *findBtn = new QPushButton(QStringLiteral("查找"), bar);
    QPushButton *resetBtn = new QPushButton(QStringLiteral("重置"), bar);
    bl->addWidget(findBtn);
    bl->addWidget(resetBtn);
    bl->addStretch(1);

    QPushButton *addBtn = new QPushButton(QStringLiteral("添加"), bar);
    m_editBtn = new QPushButton(QStringLiteral("修改"), bar);
    m_deleteBtn = new QPushButton(QStringLiteral("删除"), bar);
    QPushButton *refreshBtn = new QPushButton(QStringLiteral("刷新"), bar);
    bl->addWidget(addBtn);
    bl->addWidget(m_editBtn);
    bl->addWidget(m_deleteBtn);
    bl->addWidget(refreshBtn);
    root->addWidget(bar);

    addBtn->setStyleSheet(QStringLiteral(
        "QPushButton{background:#1f6feb;color:white;border:none;border-radius:4px;padding:5px 14px;}"
        "QPushButton:hover{background:#1a5fcc;}"));
    m_deleteBtn->setStyleSheet(QStringLiteral(
        "QPushButton{background:#ffffff;color:#c62828;border:1px solid #e0a0a0;"
        "border-radius:4px;padding:5px 14px;}"
        "QPushButton:hover{background:#fdeaea;}"));

    // 表格
    m_model = new PatientModel(this);
    m_queryModel = new QSqlQueryModel(this);

    m_view = new QTableView(this);
    m_view->setModel(m_model);
    m_view->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_view->setSelectionMode(QAbstractItemView::SingleSelection);
    m_view->setAlternatingRowColors(true);
    m_view->setSortingEnabled(true);
    m_view->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::SelectedClicked
                            | QAbstractItemView::EditKeyPressed);
    m_view->verticalHeader()->setVisible(false);
    m_view->horizontalHeader()->setStretchLastSection(true);
    m_view->horizontalHeader()->setHighlightSections(false);

    // 自定义代理：性别下拉、出生日期选择器
    m_view->setItemDelegateForColumn(PatientModel::ColSex, new SexDelegate(this));
    m_view->setItemDelegateForColumn(PatientModel::ColDob, new DateDelegate(this));
    root->addWidget(m_view, 1);

    // 底部统计
    m_statsLabel = new QLabel(this);
    m_statsLabel->setStyleSheet(QStringLiteral("color:#43536b;padding:6px 10px;"
                                               "background:#f5f7fa;border-top:1px solid #e4e8ee;"));
    root->addWidget(m_statsLabel);

    connect(back, &QPushButton::clicked, this, &PatientPage::backRequested);
    connect(findBtn, &QPushButton::clicked, this, &PatientPage::onSearch);
    connect(resetBtn, &QPushButton::clicked, this, &PatientPage::onReset);
    connect(addBtn, &QPushButton::clicked, this, &PatientPage::onAdd);
    connect(m_editBtn, &QPushButton::clicked, this, &PatientPage::onEdit);
    connect(m_deleteBtn, &QPushButton::clicked, this, &PatientPage::onDelete);
    connect(refreshBtn, &QPushButton::clicked, this, &PatientPage::onRefreshClicked);
    connect(m_searchEdit, &QLineEdit::returnPressed, this, &PatientPage::onSearch);
    connect(m_view, &QTableView::doubleClicked, this, &PatientPage::onCellDoubleClicked);
}

void PatientPage::focusSearch()
{
    m_searchEdit->setFocus();
    m_searchEdit->selectAll();
}

// ------------------------------------------------------------------ 刷新
void PatientPage::activate()
{
    m_searchMode = false;
    m_searchEdit->clear();
    m_view->setModel(m_model);
    m_model->refresh();
    m_view->resizeColumnsToContents();
    updateStats();
}

void PatientPage::onRefreshClicked()
{
    if (isSearchMode())
        applyKeyword(m_searchEdit->text());
    else
        activate();
    emit dataChanged();
}

void PatientPage::updateStats(const QString &extra)
{
    const int total = QueryService::patientCount();
    if (isSearchMode()) {
        const int hits = m_queryModel->rowCount();
        if (hits == 0) {
            m_statsLabel->setText(QStringLiteral("查询「%1」没有匹配记录　|　库内共 %2 条")
                                      .arg(m_searchEdit->text().trimmed()).arg(total));
        } else {
            m_statsLabel->setText(QStringLiteral("查询「%1」命中 %2 条　|　库内共 %3 条")
                                      .arg(m_searchEdit->text().trimmed()).arg(hits).arg(total));
        }
    } else {
        m_statsLabel->setText(QStringLiteral("共 %1 条记录　|　双击单元格可直接编辑（性别为下拉框、"
                                             "出生日期为日历选择）").arg(total));
    }
    if (!extra.isEmpty())
        m_statsLabel->setText(m_statsLabel->text() + QStringLiteral("　|　") + extra);
}

// ------------------------------------------------------------------ 查询
void PatientPage::onSearch()
{
    applyKeyword(m_searchEdit->text());
}

void PatientPage::applyKeyword(const QString &keyword)
{
    if (keyword.trimmed().isEmpty()) {
        onReset();
        return;
    }

    // 通用查询：SQL 与参数都由 QueryService 统一构造，界面不写 SQL 字符串拼接
    m_searchQuery = QSqlQuery(QSqlDatabase::database(QStringLiteral("app_conn")));
    m_searchQuery.prepare(QueryService::patientSearchSql());
    for (const QVariant &v : QueryService::patientSearchArgs(keyword))
        m_searchQuery.addBindValue(v);

    if (!m_searchQuery.exec()) {
        QMessageBox::warning(this, QStringLiteral("查询失败"),
                             QStringLiteral("SQL 执行失败：%1")
                                 .arg(m_searchQuery.lastError().text()));
        return;
    }

    m_queryModel->setQuery(m_searchQuery);
    m_searchMode = true;
    m_view->setModel(m_queryModel);
    // 查询结果只读：避免把「查询视图」当成真实表去编辑
    m_view->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_view->resizeColumnsToContents();
    m_view->horizontalHeader()->setStretchLastSection(true);
    updateStats();

    if (m_queryModel->rowCount() == 0) {
        // 查询无结果时界面状态要合理（实验要求）：给出明确提示而不是空表格让人猜
        m_statsLabel->setText(QStringLiteral("查询「%1」没有匹配记录，请更换关键字或点「重置」返回全部数据")
                                  .arg(keyword.trimmed()));
    }
}

void PatientPage::onReset()
{
    m_searchEdit->clear();
    m_searchMode = false;
    m_view->setModel(m_model);
    m_view->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::SelectedClicked
                            | QAbstractItemView::EditKeyPressed);
    m_model->refresh();
    m_view->resizeColumnsToContents();
    updateStats();
}

// ------------------------------------------------------------------ 当前行
QString PatientPage::currentId() const
{
    const QModelIndexList rows = m_view->selectionModel()
                                     ? m_view->selectionModel()->selectedRows()
                                     : QModelIndexList();
    if (rows.isEmpty())
        return QString();
    const int row = rows.first().row();
    if (isSearchMode())
        return m_queryModel->record(row).value(0).toString();
    return m_model->record(row).value(PatientModel::ColId).toString();
}

QString PatientPage::currentName() const
{
    const QModelIndexList rows = m_view->selectionModel()
                                     ? m_view->selectionModel()->selectedRows()
                                     : QModelIndexList();
    if (rows.isEmpty())
        return QString();
    const int row = rows.first().row();
    if (isSearchMode())
        return m_queryModel->record(row).value(1).toString();
    return m_model->record(row).value(PatientModel::ColName).toString();
}

QVariantMap PatientPage::currentValues() const
{
    QVariantMap map;
    const QString id = currentId();
    if (id.isEmpty())
        return map;

    const QSqlRecord rec = QueryService::patientRecord(id);
    if (rec.isEmpty())
        return map;

    for (int i = 0; i < rec.count(); ++i)
        map.insert(rec.fieldName(i), rec.value(i));
    return map;
}

void PatientPage::warn(const QString &title, const QString &text)
{
    QMessageBox::warning(this, title, text);
}

// ------------------------------------------------------------------ 表单字段定义
static QList<FieldSpec> patientSpecs(bool editing)
{
    QList<FieldSpec> specs;

    {
        FieldSpec f;
        f.column = QStringLiteral("ID");
        f.label  = QStringLiteral("编号");
        f.kind   = editing ? FieldSpec::ReadOnly : FieldSpec::ReadOnly;
        specs << f;
    }
    {
        FieldSpec f;
        f.column      = QStringLiteral("NAME");
        f.label       = QStringLiteral("姓名");
        f.required    = true;
        f.placeholder = QStringLiteral("必填，2~20 个字符");
        f.maxLength   = 20;
        specs << f;
    }
    {
        FieldSpec f;
        f.column      = QStringLiteral("ID_CARD");
        f.label       = QStringLiteral("身份证号");
        f.required    = true;
        f.placeholder = QStringLiteral("必填，18 位");
        f.maxLength   = 18;
        specs << f;
    }
    {
        FieldSpec f;
        f.column     = QStringLiteral("SEX");
        f.label      = QStringLiteral("性别");
        f.kind       = FieldSpec::Combo;
        f.comboTexts = QStringList() << QStringLiteral("男") << QStringLiteral("女");
        f.comboKeys  = QStringList() << QStringLiteral("1") << QStringLiteral("2");
        f.required   = true;
        specs << f;
    }
    {
        FieldSpec f;
        f.column = QStringLiteral("DOB");
        f.label  = QStringLiteral("出生日期");
        f.kind   = FieldSpec::Date;
        specs << f;
    }
    {
        FieldSpec f;
        f.column   = QStringLiteral("HEIGHT");
        f.label    = QStringLiteral("身高(cm)");
        f.kind     = FieldSpec::Real;
        f.maxValue = 250.0;
        specs << f;
    }
    {
        FieldSpec f;
        f.column   = QStringLiteral("WEIGHT");
        f.label    = QStringLiteral("体重(kg)");
        f.kind     = FieldSpec::Real;
        f.maxValue = 300.0;
        specs << f;
    }
    {
        FieldSpec f;
        f.column    = QStringLiteral("MOBILEPHONE");
        f.label     = QStringLiteral("手机号");
        f.placeholder = QStringLiteral("11 位手机号");
        f.maxLength = 11;
        specs << f;
    }
    {
        FieldSpec f;
        f.column   = QStringLiteral("AGE");
        f.label    = QStringLiteral("年龄");
        f.kind     = FieldSpec::Int;
        f.maxValue = 130;
        specs << f;
    }
    {
        FieldSpec f;
        f.column     = QStringLiteral("DOCTOR_ID");
        f.label      = QStringLiteral("就诊医生");
        f.kind       = FieldSpec::Combo;
        const QList<QPair<QString, QString> > docs = QueryService::doctors();
        f.comboTexts << QStringLiteral("未指定");
        f.comboKeys  << QString();
        for (const QPair<QString, QString> &d : docs) {
            f.comboTexts << d.second;
            f.comboKeys  << d.first;
        }
        specs << f;
    }
    return specs;
}

// ------------------------------------------------------------------ 新增
void PatientPage::onAdd()
{
    FormDialog dlg(QStringLiteral("添加患者"), patientSpecs(false), this);

    QVariantMap init;
    init.insert(QStringLiteral("ID"), QueryService::nextPatientId());
    init.insert(QStringLiteral("SEX"), QStringLiteral("1"));
    init.insert(QStringLiteral("DOB"), QStringLiteral("2000-01-01"));
    dlg.setValues(init);

    if (dlg.exec() != QDialog::Accepted)
        return;

    QVariantMap v = dlg.values();
    if (v.value(QStringLiteral("AGE")).toInt() <= 0)
        v.insert(QStringLiteral("AGE"),
                 QueryService::ageFromDob(v.value(QStringLiteral("DOB")).toString()));

    QString err;
    if (!QueryService::insertPatient(v, &err)) {
        // 失败不吞掉原因：重复身份证、必填缺失、长度不对都会原样提示
        warn(QStringLiteral("新增失败"), err);
        return;
    }

    QueryService::logEvent(QString(), QStringLiteral("admin"),
                           QStringLiteral("新增患者 %1（%2）")
                               .arg(v.value(QStringLiteral("NAME")).toString(),
                                    v.value(QStringLiteral("ID")).toString()));
    onReset();
    emit dataChanged();

    const int row = m_model->match(m_model->index(0, PatientModel::ColId), Qt::DisplayRole,
                                   v.value(QStringLiteral("ID")), 1,
                                   Qt::MatchExactly | Qt::MatchWrap).value(0).row();
    if (row >= 0) {
        m_view->selectRow(row);
        m_view->scrollTo(m_model->index(row, 0));
    }
    m_statsLabel->setText(m_statsLabel->text() + QStringLiteral("　|　已新增 %1")
                              .arg(v.value(QStringLiteral("NAME")).toString()));
}

// ------------------------------------------------------------------ 修改
void PatientPage::onEdit()
{
    const QString id = currentId();
    if (id.isEmpty()) {
        warn(QStringLiteral("未选中记录"), QStringLiteral("请先在表格中选中一位患者。"));
        return;
    }

    const QVariantMap old = currentValues();
    if (old.isEmpty()) {
        warn(QStringLiteral("记录不存在"), QStringLiteral("该记录可能已被删除，请刷新后重试。"));
        return;
    }

    FormDialog dlg(QStringLiteral("修改患者信息 - %1").arg(id), patientSpecs(true), this);
    QVariantMap init = old;
    init.insert(QStringLiteral("SEX"), QString::number(old.value(QStringLiteral("SEX")).toInt()));
    dlg.setValues(init);

    if (dlg.exec() != QDialog::Accepted)
        return;

    QVariantMap v = dlg.values();
    if (v.value(QStringLiteral("AGE")).toInt() <= 0)
        v.insert(QStringLiteral("AGE"),
                 QueryService::ageFromDob(v.value(QStringLiteral("DOB")).toString()));

    QString err;
    if (!QueryService::updatePatient(id, v, &err)) {
        warn(QStringLiteral("修改失败"), err);
        return;
    }
    QueryService::logEvent(QString(), QStringLiteral("admin"),
                           QStringLiteral("修改患者 %1（%2）").arg(id, v.value(
                               QStringLiteral("NAME")).toString()));

    onRefreshClicked();
    emit dataChanged();
    m_statsLabel->setText(m_statsLabel->text() + QStringLiteral("　|　已保存 %1 的修改").arg(id));
}

// ------------------------------------------------------------------ 删除
void PatientPage::onDelete()
{
    const QString id = currentId();
    if (id.isEmpty()) {
        warn(QStringLiteral("未选中记录"), QStringLiteral("请先在表格中选中一位患者。"));
        return;
    }
    const QString name = currentName();

    // 删除必须二次确认（实验要求）
    QMessageBox box(QMessageBox::Question, QStringLiteral("确认删除"),
                    QStringLiteral("确定要删除患者「%1」（编号 %2）吗？\n\n"
                                   "该操作会直接写入数据库，删除后不可恢复。").arg(name, id),
                    QMessageBox::NoButton, this);
    QAbstractButton *yes = box.addButton(QStringLiteral("确认删除"), QMessageBox::AcceptRole);
    box.addButton(QStringLiteral("取消"), QMessageBox::RejectRole);
    if (QPushButton *no = qobject_cast<QPushButton *>(box.buttons().last()))
        box.setDefaultButton(no);
    box.exec();
    if (box.clickedButton() != yes)
        return;

    QString err;
    if (!QueryService::deletePatient(id, &err)) {
        warn(QStringLiteral("删除失败"), err);
        return;
    }
    QueryService::logEvent(QString(), QStringLiteral("admin"),
                           QStringLiteral("删除患者 %1（%2）").arg(name, id));
    onRefreshClicked();
    emit dataChanged();
    m_statsLabel->setText(m_statsLabel->text() + QStringLiteral("　|　已删除 %1（%2）").arg(name, id));
}

// ------------------------------------------------------------------ 双击
void PatientPage::onCellDoubleClicked(const QModelIndex &index)
{
    if (!index.isValid())
        return;
    // 查询结果只读，双击直接进入「修改」对话框；可编辑模式下双击则交给代理就地编辑
    if (isSearchMode())
        onEdit();
}
