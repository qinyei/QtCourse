#ifndef QUERYSERVICE_H
#define QUERYSERVICE_H

#include <QList>
#include <QPair>
#include <QSqlRecord>
#include <QString>
#include <QStringList>
#include <QVariantMap>

/**
 * 数据访问层（Model 一侧的「业务与数据」部分）。
 *
 * 视图层只调用本类的方法，不写 SQL、不碰 QSqlQuery：
 *  - 登录校验（区分正确/错误凭据、账号不存在）
 *  - 患者记录的增删改查（全部使用 QSqlQuery 预处理语句 + 事务）
 *  - 通用查询 SQL 的构造（供 QSqlQueryModel 绑定使用）
 *  - 操作日志（History 表）
 */
class QueryService
{
public:
    struct LoginResult {
        bool    ok = false;
        QString message;    // 失败原因 / 成功提示
        QString userId;
        QString fullName;
        QString role;
    };

    // ---- 登录 ----
    static LoginResult login(const QString &username, const QString &password);

    // ---- 操作日志（选做项：用户操作记录） ----
    static void logEvent(const QString &userId, const QString &username, const QString &event);
    static QString lastEvent();

    // ---- 患者 ----
    static QSqlRecord patientRecord(const QString &id);        // 按 ID 取一条完整记录
    static bool insertPatient(const QVariantMap &values, QString *err);
    static bool updatePatient(const QString &id, const QVariantMap &values, QString *err);
    static bool deletePatient(const QString &id, QString *err);
    static QString nextPatientId();
    static int   patientCount();
    static bool  idCardExists(const QString &idCard, const QString &exceptId, QString *err);

    // ---- 通用查询（QSqlQuery 绑定参数版） ----
    static QString     patientSearchSql();
    static QVariantList patientSearchArgs(const QString &keyword);

    // ---- 下拉框数据 ----
    static QList<QPair<QString, QString> > departments();   // (ID, NAME)
    static QList<QPair<QString, QString> > doctors();       // (ID, "姓名（科室）")
    static QString departmentName(const QString &id);

    // ---- 医生 / 科室 / 操作记录 的通用执行入口 ----
    static bool runSql(const QString &sql, const QVariantList &binds, QString *err);
    static bool deleteRow(const QString &table, const QString &id,
                          const QString &idColumn, QString *err);
    static int  countOf(const QString &sql, const QVariantList &binds = QVariantList());

    // 生成下一个业务编号（如 DC05 / D005）：prefix + 序号，序号补零到 width 位
    static QString nextId(const QString &table, const QString &idColumn,
                          const QString &prefix, int width);

    // ---- 年龄计算工具 ----
    static int ageFromDob(const QString &dob);
};

#endif // QUERYSERVICE_H
