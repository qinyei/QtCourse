#include "crudpage.h"

#include "appinfo.h"
#include "service/queryservice.h"

#include <QAbstractButton>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlRecord>
#include <QTableView>
#include <QVBoxLayout>

CrudPage::CrudPage(const Config &config, QWidget *parent)
    : QWidget(parent)
    , m_cfg(config)
{
    buildUi();
    activate();
}

void CrudPage::buildUi()
{
    QVBoxLayout *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // 标题栏
    QWidget *header = new QWidget(this);
    header->setObjectName(QStringLiteral("pageHeader"));
    QHBoxLayout *hl = new QHBoxLayout(header);
    hl->setContentsMargins(10, 6, 10, 6);
    QPushButton *back = new QPushButton(QStringLiteral("‹ 返回"), header);
    back->setFlat(true);
    back->setCursor(Qt::PointingHandCursor);
    back->setStyleSheet(QStringLiteral("font-size:14px;color:#1f6feb;border:none;"));
    hl->addWidget(back);
    QLabel *title = new QLabel(m_cfg.title, header);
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

    if (!m_cfg.searchSql.isEmpty()) {
        m_searchEdit = new QLineEdit(bar);
        m_searchEdit->setPlaceholderText(QStringLiteral("输入关键字查询（留空=全部）"));
        m_searchEdit->setClearButtonEnabled(true);
        m_searchEdit->setMinimumWidth(260);
        bl->addWidget(m_searchEdit);
        QPushButton *findBtn = new QPushButton(QStringLiteral("查找"), bar);
        QPushButton *resetBtn = new QPushButton(QStringLiteral("重置"), bar);
        bl->addWidget(findBtn);
        bl->addWidget(resetBtn);
        connect(findBtn, &QPushButton::clicked, this, &CrudPage::onSearch);
        connect(resetBtn, &QPushButton::clicked, this, &CrudPage::onReset);
        connect(m_searchEdit, &QLineEdit::returnPressed, this, &CrudPage::onSearch);
    }

    bl->addStretch(1);
    if (m_cfg.allowCrud) {
        QPushButton *addBtn = new QPushButton(QStringLiteral("添加"), bar);
        QPushButton *editBtn = new QPushButton(QStringLiteral("修改"), bar);
        QPushButton *delBtn = new QPushButton(QStringLiteral("删除"), bar);
        QPushButton *refreshBtn = new QPushButton(QStringLiteral("刷新"), bar);
        addBtn->setStyleSheet(QStringLiteral(
            "QPushButton{background:#1f6feb;color:white;border:none;border-radius:4px;"
            "padding:5px 14px;}QPushButton:hover{background:#1a5fcc;}"));
        bl->addWidget(addBtn);
        bl->addWidget(editBtn);
        bl->addWidget(delBtn);
        bl->addWidget(refreshBtn);
        connect(addBtn, &QPushButton::clicked, this, &CrudPage::onAdd);
        connect(editBtn, &QPushButton::clicked, this, &CrudPage::onEdit);
        connect(delBtn, &QPushButton::clicked, this, &CrudPage::onDelete);
        connect(refreshBtn, &QPushButton::clicked, this, &CrudPage::onRefresh);
    } else {
        QPushButton *refreshBtn = new QPushButton(QStringLiteral("刷新"), bar);
        bl->addWidget(refreshBtn);
        connect(refreshBtn, &QPushButton::clicked, this, &CrudPage::onRefresh);
    }
    root->addWidget(bar);

    // 表格
    m_model = new QSqlQueryModel(this);
    m_view = new QTableView(this);
    m_view->setModel(m_model);
    m_view->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_view->setSelectionMode(QAbstractItemView::SingleSelection);
    m_view->setAlternatingRowColors(true);
    m_view->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_view->verticalHeader()->setVisible(false);
    m_view->horizontalHeader()->setStretchLastSection(true);
    m_view->horizontalHeader()->setHighlightSections(false);
    root->addWidget(m_view, 1);

    m_statsLabel = new QLabel(this);
    m_statsLabel->setStyleSheet(QStringLiteral("color:#43536b;padding:6px 10px;"
                                               "background:#f5f7fa;border-top:1px solid #e4e8ee;"));
    root->addWidget(m_statsLabel);

    connect(back, &QPushButton::clicked, this, &CrudPage::backRequested);
    connect(m_view, &QTableView::doubleClicked, this, [this](const QModelIndex &) {
        if (m_cfg.allowCrud)
            onEdit();
    });
}

void CrudPage::activate()
{
    m_searchMode = false;
    if (m_searchEdit)
        m_searchEdit->clear();
    onRefresh();
}

void CrudPage::onRefresh()
{
    const QString sql = m_searchMode && !m_cfg.searchSql.isEmpty() && m_searchEdit
                            ? m_cfg.searchSql
                            : m_cfg.listSql;
    if (m_searchMode) {
        applyKeyword(m_searchEdit->text());
        return;
    }
    m_model->setQuery(sql, QSqlDatabase::database(QStringLiteral("app_conn")));
    if (m_model->lastError().isValid()) {
        warn(QStringLiteral("查询失败"), m_model->lastError().text());
    }
    m_view->resizeColumnsToContents();
    m_view->horizontalHeader()->setStretchLastSection(true);
    updateStats();
}

void CrudPage::onSearch()
{
    applyKeyword(m_searchEdit->text());
}

void CrudPage::applyKeyword(const QString &keyword)
{
    if (keyword.trimmed().isEmpty()) {
        onReset();
        return;
    }
    m_searchQuery = QSqlQuery(QSqlDatabase::database(QStringLiteral("app_conn")));
    m_searchQuery.prepare(m_cfg.searchSql);
    const QString pattern = QStringLiteral("%") + keyword.trimmed() + QStringLiteral("%");
    for (int i = 0; i < 4; ++i)
        m_searchQuery.addBindValue(pattern);
    if (!m_searchQuery.exec()) {
        warn(QStringLiteral("查询失败"), m_searchQuery.lastError().text());
        return;
    }
    m_searchMode = true;
    m_model->setQuery(m_searchQuery);
    m_view->resizeColumnsToContents();
    if (m_model->rowCount() == 0)
        m_statsLabel->setText(QStringLiteral("查询「%1」没有匹配记录，点「重置」查看全部")
                                  .arg(keyword.trimmed()));
    else
        updateStats();
}

void CrudPage::onReset()
{
    m_searchMode = false;
    if (m_searchEdit)
        m_searchEdit->clear();
    m_model->setQuery(m_cfg.listSql, QSqlDatabase::database(QStringLiteral("app_conn")));
    m_view->resizeColumnsToContents();
    updateStats();
}

void CrudPage::updateStats()
{
    const int rows = m_model->rowCount();
    if (rows == 0 && !m_cfg.emptyHint.isEmpty())
        m_statsLabel->setText(m_cfg.emptyHint);
    else
        m_statsLabel->setText(QStringLiteral("共 %1 条记录").arg(rows));
}

QString CrudPage::currentId() const
{
    if (!m_view->selectionModel())
        return QString();
    const QModelIndexList rows = m_view->selectionModel()->selectedRows();
    if (rows.isEmpty())
        return QString();
    return m_model->record(rows.first().row()).value(0).toString();
}

QVariantMap CrudPage::rawRecord(const QString &id) const
{
    QVariantMap map;
    QSqlQuery q(QSqlDatabase::database(QStringLiteral("app_conn")));
    q.prepare(QStringLiteral("SELECT * FROM %1 WHERE %2 = ?").arg(m_cfg.table, m_cfg.idColumn));
    q.addBindValue(id);
    if (q.exec() && q.next()) {
        const QSqlRecord rec = q.record();
        for (int i = 0; i < rec.count(); ++i)
            map.insert(rec.fieldName(i), rec.value(i));
    }
    return map;
}

void CrudPage::warn(const QString &title, const QString &text)
{
    QMessageBox::warning(this, title, text);
}

// ------------------------------------------------------------------ 增
void CrudPage::onAdd()
{
    if (!m_cfg.allowCrud || m_cfg.specs.isEmpty())
        return;

    FormDialog dlg(QStringLiteral("添加%1").arg(m_cfg.title.left(m_cfg.title.size() - 2)), m_cfg.specs, this);
    QVariantMap init;
    if (!m_cfg.idPrefix.isEmpty())
        init.insert(m_cfg.idColumn,
                    QueryService::nextId(m_cfg.table, m_cfg.idColumn, m_cfg.idPrefix, m_cfg.idWidth));
    dlg.setValues(init);
    if (dlg.exec() != QDialog::Accepted)
        return;

    const QVariantMap v = dlg.values();
    QStringList cols;
    QVariantList binds;
    for (const FieldSpec &spec : m_cfg.specs) {
        if (!v.contains(spec.column))
            continue;
        const QVariant val = v.value(spec.column);
        // 未填写的可选字段存 NULL，而不是空字符串
        if (val.toString().trimmed().isEmpty() && !spec.required)
            continue;
        cols << spec.column;
        binds << val;
    }

    QStringList holders;
    for (int i = 0; i < cols.size(); ++i)
        holders << QStringLiteral("?");

    QString err;
    const QString sql = QStringLiteral("INSERT INTO %1(%2) VALUES(%3)")
                            .arg(m_cfg.table, cols.join(QStringLiteral(",")),
                                 holders.join(QStringLiteral(",")));
    if (!QueryService::runSql(sql, binds, &err)) {
        warn(QStringLiteral("添加失败"), err);
        return;
    }
    QueryService::logEvent(QString(), QStringLiteral("admin"),
                           QStringLiteral("新增%1：%2").arg(m_cfg.title.left(m_cfg.title.size() - 2),
                                                          v.value(m_cfg.specs.value(1).column).toString()));
    onReset();
}

// ------------------------------------------------------------------ 改
void CrudPage::onEdit()
{
    if (!m_cfg.allowCrud || m_cfg.specs.isEmpty())
        return;
    const QString id = currentId();
    if (id.isEmpty()) {
        warn(QStringLiteral("未选中记录"), QStringLiteral("请先在表格中选中一行。"));
        return;
    }
    const QVariantMap old = rawRecord(id);
    if (old.isEmpty()) {
        warn(QStringLiteral("记录不存在"), QStringLiteral("该记录可能已被删除，请刷新。"));
        return;
    }

    FormDialog dlg(QStringLiteral("修改%1 - %2")
                       .arg(m_cfg.title.left(m_cfg.title.size() - 2), id), m_cfg.specs, this);
    dlg.setValues(old);
    if (dlg.exec() != QDialog::Accepted)
        return;

    const QVariantMap v = dlg.values();
    QStringList sets;
    QVariantList binds;
    for (const FieldSpec &spec : m_cfg.specs) {
        if (spec.column == m_cfg.idColumn || !v.contains(spec.column))
            continue;
        sets << spec.column + QStringLiteral(" = ?");
        binds << v.value(spec.column);
    }
    binds << id;

    QString err;
    const QString sql = QStringLiteral("UPDATE %1 SET %2 WHERE %3 = ?")
                            .arg(m_cfg.table, sets.join(QStringLiteral(", ")), m_cfg.idColumn);
    if (!QueryService::runSql(sql, binds, &err)) {
        warn(QStringLiteral("修改失败"), err);
        return;
    }
    QueryService::logEvent(QString(), QStringLiteral("admin"),
                           QStringLiteral("修改%1：%2").arg(m_cfg.title.left(m_cfg.title.size() - 2), id));
    onReset();
}

// ------------------------------------------------------------------ 删
void CrudPage::onDelete()
{
    if (!m_cfg.allowCrud)
        return;
    const QString id = currentId();
    if (id.isEmpty()) {
        warn(QStringLiteral("未选中记录"), QStringLiteral("请先在表格中选中一行。"));
        return;
    }

    QMessageBox box(QMessageBox::Question, QStringLiteral("确认删除"),
                    QStringLiteral("确定删除编号为 %1 的记录吗？").arg(id),
                    QMessageBox::NoButton, this);
    QAbstractButton *yes = box.addButton(QStringLiteral("确认删除"), QMessageBox::AcceptRole);
    box.addButton(QStringLiteral("取消"), QMessageBox::RejectRole);
    if (QPushButton *no = qobject_cast<QPushButton *>(box.buttons().last()))
        box.setDefaultButton(no);
    box.exec();
    if (box.clickedButton() != yes)
        return;

    QString err;
    if (!QueryService::deleteRow(m_cfg.table, id, m_cfg.idColumn, &err)) {
        // 被外键引用时 SQLite 会拒绝删除，这里把原因如实展示
        warn(QStringLiteral("删除失败"),
             err + QStringLiteral("\n\n若该记录被患者/医生引用，请先处理关联数据。"));
        return;
    }
    QueryService::logEvent(QString(), QStringLiteral("admin"),
                           QStringLiteral("删除%1：%2").arg(m_cfg.title.left(m_cfg.title.size() - 2), id));
    onReset();
}
