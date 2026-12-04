#ifndef CRUDPAGE_H
#define CRUDPAGE_H

#include "formdialog.h"

#include <QList>
#include <QSqlQuery>
#include <QSqlQueryModel>
#include <QWidget>
#include <QVariantMap>

class QTableView;
class QLineEdit;
class QLabel;

/**
 * 通用「表格式管理页」。
 *
 * 医生管理 / 科室管理 / 用户操作记录 三个页面结构一致（列表 + 可选查询 + 增删改），
 * 差异（表名、显示用 JOIN、表单字段）用 Config 描述，避免复制三份几乎相同的代码。
 * 操作记录页把 allowCrud 设为 false 即变成只读查询页。
 */
class CrudPage : public QWidget
{
    Q_OBJECT
public:
    struct Config {
        QString            title;
        QString            table;        // 物理表名
        QString            listSql;      // 列表 SQL（可含 JOIN，第一列必须是主键）
        QString            searchSql;    // 可选：含 4 个 ? 的模糊查询 SQL
        QString            idColumn = QStringLiteral("ID");
        QString            idPrefix;     // 空 = 不自动编号
        int                idWidth = 2;
        QList<FieldSpec>   specs;        // 表单字段（为空则不可编辑）
        bool               allowCrud = true;
        QString            emptyHint;    // 空表时的提示
    };

    explicit CrudPage(const Config &config, QWidget *parent = nullptr);

    void activate();

signals:
    void backRequested();

private slots:
    void onSearch();
    void onReset();
    void onAdd();
    void onEdit();
    void onDelete();
    void onRefresh();

private:
    void        buildUi();
    void        applyKeyword(const QString &keyword);
    QString     currentId() const;
    QVariantMap rawRecord(const QString &id) const;
    void        updateStats();
    void        warn(const QString &title, const QString &text);

    Config          m_cfg;
    QSqlQueryModel *m_model = nullptr;
    QSqlQuery       m_searchQuery;
    QTableView     *m_view = nullptr;
    QLineEdit      *m_searchEdit = nullptr;
    QLabel         *m_statsLabel = nullptr;
    bool            m_searchMode = false;
};

#endif // CRUDPAGE_H
