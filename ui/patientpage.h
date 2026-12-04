#ifndef PATIENTPAGE_H
#define PATIENTPAGE_H

#include <QSqlQuery>
#include <QSqlQueryModel>
#include <QWidget>

class PatientModel;
class QTableView;
class QLineEdit;
class QLabel;
class QPushButton;

/**
 * 患者管理页：列表显示 + 通用查询 + 新增 + 修改 + 删除。
 *
 * 【两套模型的用意】
 *  - m_tableModel（PatientModel : QSqlTableModel）：可编辑的表格模型，支撑代理就地编辑；
 *  - m_queryModel（QSqlQueryModel + QueryService 的通用查询 SQL）：查询结果只读展示，
 *    一条 SQL 通过 LIKE 覆盖 姓名/身份证/手机号/编号 四个字段。
 * 查询为空时回到 tableModel，因此不需要写两套界面。
 */
class PatientPage : public QWidget
{
    Q_OBJECT
public:
    explicit PatientPage(QWidget *parent = nullptr);

    void activate();         // 每次进入本页调用：重读数据库 + 刷新计数
    void focusSearch();      // 便于外部（菜单/快捷键）聚焦搜索框

signals:
    void backRequested();
    void dataChanged();      // 数据变化时通知主窗口刷新状态栏

private slots:
    void onSearch();
    void onReset();
    void onAdd();
    void onEdit();
    void onDelete();
    void onRefreshClicked();
    void onCellDoubleClicked(const QModelIndex &index);

private:
    void   buildUi();
    void   applyKeyword(const QString &keyword);
    QString currentId() const;
    QString currentName() const;
    QVariantMap currentValues() const;
    bool   isSearchMode() const { return m_searchMode; }
    void   updateStats(const QString &extra = QString());
    void   warn(const QString &title, const QString &text);

    PatientModel    *m_model = nullptr;
    QSqlQueryModel  *m_queryModel = nullptr;
    QSqlQuery        m_searchQuery;
    QTableView      *m_view = nullptr;
    QLineEdit       *m_searchEdit = nullptr;
    QLabel          *m_statsLabel = nullptr;
    QPushButton     *m_editBtn = nullptr;
    QPushButton     *m_deleteBtn = nullptr;
    bool             m_searchMode = false;
};

#endif // PATIENTPAGE_H
