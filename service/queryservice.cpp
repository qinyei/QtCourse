#include "queryservice.h"

#include <QDate>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace {

QSqlDatabase conn()
{
    return QSqlDatabase::database(QStringLiteral("app_conn"));
}

// 统一的失败信息：把驱动原文带上，界面能直接展示给用户看
QString failText(const QSqlQuery &q, const QString &prefix)
{
    return QStringLiteral("%1：%2").arg(prefix, q.lastError().text());
}

} // namespace

// ------------------------------------------------------------------ 登录
QueryService::LoginResult QueryService::login(const QString &username, const QString &password)
{
    LoginResult r;

    if (username.trimmed().isEmpty()) {
        r.message = QStringLiteral("请输入用户名。");
        return r;
    }
    if (password.isEmpty()) {
        r.message = QStringLiteral("请输入密码。");
        return r;
    }

    QSqlQuery q(conn());
    q.prepare(QStringLiteral(
        "SELECT ID, FULLNAME, PASSWORD, ROLE FROM User WHERE USERNAME = ?"));
    q.addBindValue(username.trimmed());
    if (!q.exec()) {
        r.message = failText(q, QStringLiteral("查询用户失败"));
        return r;
    }

    if (!q.next()) {
        // 账号不存在与口令错误分开提示，便于排查（报告中的异常场景之一）
        r.message = QStringLiteral("用户名「%1」不存在。").arg(username.trimmed());
        return r;
    }

    const QString dbPwd = q.value(2).toString();
    if (dbPwd != password) {
        r.message = QStringLiteral("密码错误，请重新输入。");
        return r;
    }

    r.ok       = true;
    r.userId   = q.value(0).toString();
    r.fullName = q.value(1).toString();
    r.role     = q.value(3).toString();
    r.message  = QStringLiteral("登录成功，欢迎 %1。").arg(r.fullName);
    return r;
}

// ------------------------------------------------------------------ 操作日志
void QueryService::logEvent(const QString &userId, const QString &username, const QString &event)
{
    QSqlQuery q(conn());
    q.prepare(QStringLiteral(
        "INSERT INTO History(USER_ID, USERNAME, EVENT, TIMESTAMP) "
        "VALUES(?, ?, ?, datetime('now','localtime'))"));
    q.addBindValue(userId);
    q.addBindValue(username);
    q.addBindValue(event);
    q.exec();   // 日志失败不打断主流程
}

QString QueryService::lastEvent()
{
    QSqlQuery q(conn());
    if (q.exec(QStringLiteral("SELECT EVENT FROM History ORDER BY ID DESC LIMIT 1")) && q.next())
        return q.value(0).toString();
    return QString();
}

// ------------------------------------------------------------------ 患者
QSqlRecord QueryService::patientRecord(const QString &id)
{
    QSqlQuery q(conn());
    q.prepare(QStringLiteral(
        "SELECT ID, ID_CARD, NAME, SEX, DOB, HEIGHT, WEIGHT, MOBILEPHONE, AGE, DOCTOR_ID "
        "FROM Patient WHERE ID = ?"));
    q.addBindValue(id);
    if (!q.exec() || !q.next())
        return QSqlRecord();
    return q.record();
}

bool QueryService::idCardExists(const QString &idCard, const QString &exceptId, QString *err)
{
    QSqlQuery q(conn());
    if (exceptId.isEmpty()) {
        q.prepare(QStringLiteral("SELECT COUNT(*) FROM Patient WHERE ID_CARD = ?"));
        q.addBindValue(idCard);
    } else {
        q.prepare(QStringLiteral("SELECT COUNT(*) FROM Patient WHERE ID_CARD = ? AND ID <> ?"));
        q.addBindValue(idCard);
        q.addBindValue(exceptId);
    }
    if (!q.exec() || !q.next()) {
        if (err)
            *err = failText(q, QStringLiteral("校验身份证号失败"));
        return false;
    }
    return q.value(0).toInt() > 0;
}

QString QueryService::nextPatientId()
{
    QSqlQuery q(conn());
    if (q.exec(QStringLiteral("SELECT IFNULL(MAX(CAST(SUBSTR(ID,2) AS INTEGER)),0) FROM Patient"))
            && q.next()) {
        return QStringLiteral("P%1").arg(q.value(0).toInt() + 1, 4, 10, QLatin1Char('0'));
    }
    return QStringLiteral("P0001");
}

int QueryService::patientCount()
{
    return countOf(QStringLiteral("SELECT COUNT(*) FROM Patient"));
}

bool QueryService::insertPatient(const QVariantMap &v, QString *err)
{
    // 必填校验（实验要求：新增记录应检查必要字段）
    if (v.value(QStringLiteral("NAME")).toString().trimmed().isEmpty()) {
        if (err) *err = QStringLiteral("姓名不能为空。");
        return false;
    }
    const QString idCard = v.value(QStringLiteral("ID_CARD")).toString().trimmed();
    if (idCard.isEmpty()) {
        if (err) *err = QStringLiteral("身份证号不能为空。");
        return false;
    }
    if (idCard.length() != 18) {
        if (err) *err = QStringLiteral("身份证号应为 18 位，当前 %1 位。").arg(idCard.length());
        return false;
    }
    if (idCardExists(idCard, QString(), err)) {
        if (err) *err = QStringLiteral("身份证号「%1」已存在，不能重复建档。").arg(idCard);
        return false;
    }

    QString id = v.value(QStringLiteral("ID")).toString().trimmed();
    if (id.isEmpty())
        id = nextPatientId();

    QSqlDatabase db = conn();
    db.transaction();
    QSqlQuery q(db);
    q.prepare(QStringLiteral(
        "INSERT INTO Patient(ID, ID_CARD, NAME, SEX, DOB, HEIGHT, WEIGHT, "
        "MOBILEPHONE, AGE, DOCTOR_ID) VALUES(?,?,?,?,?,?,?,?,?,?)"));
    q.addBindValue(id);
    q.addBindValue(idCard);
    q.addBindValue(v.value(QStringLiteral("NAME")).toString().trimmed());
    q.addBindValue(v.value(QStringLiteral("SEX"), 1).toInt());
    q.addBindValue(v.value(QStringLiteral("DOB")).toString());
    q.addBindValue(v.value(QStringLiteral("HEIGHT")));
    q.addBindValue(v.value(QStringLiteral("WEIGHT")));
    q.addBindValue(v.value(QStringLiteral("MOBILEPHONE")).toString().trimmed());
    q.addBindValue(v.value(QStringLiteral("AGE")).toInt());
    q.addBindValue(v.value(QStringLiteral("DOCTOR_ID")).toString());

    if (!q.exec()) {
        if (err) *err = failText(q, QStringLiteral("新增患者失败"));
        db.rollback();
        return false;
    }
    if (!db.commit()) {
        if (err) *err = QStringLiteral("提交事务失败：%1").arg(db.lastError().text());
        db.rollback();
        return false;
    }
    return true;
}

bool QueryService::updatePatient(const QString &id, const QVariantMap &v, QString *err)
{
    if (v.value(QStringLiteral("NAME")).toString().trimmed().isEmpty()) {
        if (err) *err = QStringLiteral("姓名不能为空。");
        return false;
    }
    const QString idCard = v.value(QStringLiteral("ID_CARD")).toString().trimmed();
    if (idCard.length() != 18) {
        if (err) *err = QStringLiteral("身份证号应为 18 位，当前 %1 位。").arg(idCard.length());
        return false;
    }
    if (idCardExists(idCard, id, err)) {
        if (err) *err = QStringLiteral("身份证号「%1」已被其他患者使用。").arg(idCard);
        return false;
    }

    QSqlDatabase db = conn();
    db.transaction();
    QSqlQuery q(db);
    q.prepare(QStringLiteral(
        "UPDATE Patient SET ID_CARD=?, NAME=?, SEX=?, DOB=?, HEIGHT=?, WEIGHT=?, "
        "MOBILEPHONE=?, AGE=?, DOCTOR_ID=? WHERE ID=?"));
    q.addBindValue(idCard);
    q.addBindValue(v.value(QStringLiteral("NAME")).toString().trimmed());
    q.addBindValue(v.value(QStringLiteral("SEX"), 1).toInt());
    q.addBindValue(v.value(QStringLiteral("DOB")).toString());
    q.addBindValue(v.value(QStringLiteral("HEIGHT")));
    q.addBindValue(v.value(QStringLiteral("WEIGHT")));
    q.addBindValue(v.value(QStringLiteral("MOBILEPHONE")).toString().trimmed());
    q.addBindValue(v.value(QStringLiteral("AGE")).toInt());
    q.addBindValue(v.value(QStringLiteral("DOCTOR_ID")).toString());
    q.addBindValue(id);

    if (!q.exec()) {
        if (err) *err = failText(q, QStringLiteral("修改患者失败"));
        db.rollback();
        return false;
    }
    if (q.numRowsAffected() == 0) {
        if (err) *err = QStringLiteral("记录不存在或已被删除（ID=%1）。").arg(id);
        db.rollback();
        return false;
    }
    if (!db.commit()) {
        if (err) *err = QStringLiteral("提交事务失败：%1").arg(db.lastError().text());
        db.rollback();
        return false;
    }
    return true;
}

bool QueryService::deletePatient(const QString &id, QString *err)
{
    QSqlDatabase db = conn();
    db.transaction();
    QSqlQuery q(db);
    q.prepare(QStringLiteral("DELETE FROM Patient WHERE ID = ?"));
    q.addBindValue(id);
    if (!q.exec()) {
        if (err) *err = failText(q, QStringLiteral("删除患者失败"));
        db.rollback();
        return false;
    }
    if (q.numRowsAffected() == 0) {
        if (err) *err = QStringLiteral("记录不存在（ID=%1）。").arg(id);
        db.rollback();
        return false;
    }
    if (!db.commit()) {
        if (err) *err = QStringLiteral("提交事务失败：%1").arg(db.lastError().text());
        db.rollback();
        return false;
    }
    return true;
}

// ------------------------------------------------------------------ 通用查询
QString QueryService::patientSearchSql()
{
    // 一条 SQL 同时满足「列表显示」与「多字段模糊查询」：
    // 关键字为空时 LIKE '%%' 命中全部记录，界面无需切换两套模型。
    return QStringLiteral(
        "SELECT p.ID           AS 编号, "
        "       p.NAME         AS 姓名, "
        "       CASE p.SEX WHEN 1 THEN '男' ELSE '女' END AS 性别, "
        "       p.ID_CARD      AS 身份证号, "
        "       p.DOB          AS 出生日期, "
        "       p.AGE          AS 年龄, "
        "       p.HEIGHT       AS 身高, "
        "       p.WEIGHT       AS 体重, "
        "       p.MOBILEPHONE  AS 手机号, "
        "       IFNULL(d.NAME,'未指定') AS 就诊医生, "
        "       IFNULL(dp.NAME,'—')     AS 科室, "
        "       p.CREATEDTIMESTAMP AS 建档时间 "
        "FROM Patient p "
        "LEFT JOIN Doctor d     ON p.DOCTOR_ID = d.ID "
        "LEFT JOIN Department dp ON d.DEPARTMENT_ID = dp.ID "
        "WHERE p.NAME LIKE ? OR p.ID_CARD LIKE ? OR p.MOBILEPHONE LIKE ? OR p.ID LIKE ? "
        "ORDER BY p.ID");
}

QVariantList QueryService::patientSearchArgs(const QString &keyword)
{
    // 注意：不能用 "%...%" 的 arg 写法（QString 里 % 不是转义符，会拼出 %%%x%%）
    const QString pattern = QStringLiteral("%") + keyword.trimmed() + QStringLiteral("%");
    return QVariantList() << pattern << pattern << pattern << pattern;
}

// ------------------------------------------------------------------ 下拉数据
QList<QPair<QString, QString> > QueryService::departments()
{
    QList<QPair<QString, QString> > list;
    QSqlQuery q(conn());
    if (q.exec(QStringLiteral("SELECT ID, NAME FROM Department ORDER BY ID"))) {
        while (q.next())
            list.append(qMakePair(q.value(0).toString(), q.value(1).toString()));
    }
    return list;
}

QList<QPair<QString, QString> > QueryService::doctors()
{
    QList<QPair<QString, QString> > list;
    QSqlQuery q(conn());
    if (q.exec(QStringLiteral(
            "SELECT d.ID, d.NAME || IFNULL('（' || dp.NAME || '）','') "
            "FROM Doctor d LEFT JOIN Department dp ON d.DEPARTMENT_ID = dp.ID "
            "ORDER BY d.ID"))) {
        while (q.next())
            list.append(qMakePair(q.value(0).toString(), q.value(1).toString()));
    }
    return list;
}

QString QueryService::departmentName(const QString &id)
{
    QSqlQuery q(conn());
    q.prepare(QStringLiteral("SELECT NAME FROM Department WHERE ID = ?"));
    q.addBindValue(id);
    if (q.exec() && q.next())
        return q.value(0).toString();
    return QStringLiteral("未指定");
}

// ------------------------------------------------------------------ 通用执行
bool QueryService::runSql(const QString &sql, const QVariantList &binds, QString *err)
{
    QSqlQuery q(conn());
    if (!q.prepare(sql)) {
        if (err) *err = failText(q, QStringLiteral("SQL 预处理失败"));
        return false;
    }
    for (const QVariant &b : binds)
        q.addBindValue(b);
    if (!q.exec()) {
        if (err) *err = failText(q, QStringLiteral("执行失败"));
        return false;
    }
    return true;
}

bool QueryService::deleteRow(const QString &table, const QString &id,
                             const QString &idColumn, QString *err)
{
    return runSql(QStringLiteral("DELETE FROM %1 WHERE %2 = ?").arg(table, idColumn),
                  QVariantList() << id, err);
}

int QueryService::countOf(const QString &sql, const QVariantList &binds)
{
    QSqlQuery q(conn());
    if (!q.prepare(sql))
        return 0;
    for (const QVariant &b : binds)
        q.addBindValue(b);
    if (q.exec() && q.next())
        return q.value(0).toInt();
    return 0;
}

QString QueryService::nextId(const QString &table, const QString &idColumn,
                             const QString &prefix, int width)
{
    // 取「去掉前缀后的数字部分」的最大值再 +1，避免删掉中间记录后编号重复
    const QString sql = QStringLiteral(
        "SELECT IFNULL(MAX(CAST(SUBSTR(%1, %2) AS INTEGER)), 0) FROM %3")
        .arg(idColumn).arg(prefix.length() + 1).arg(table);
    const int maxNo = countOf(sql);
    return prefix + QStringLiteral("%1").arg(maxNo + 1, width, 10, QLatin1Char('0'));
}

// ------------------------------------------------------------------ 年龄
int QueryService::ageFromDob(const QString &dob)
{
    const QDate d = QDate::fromString(dob, QStringLiteral("yyyy-MM-dd"));
    if (!d.isValid())
        return 0;
    const QDate today = QDate::currentDate();
    int age = today.year() - d.year();
    if (today.month() < d.month() || (today.month() == d.month() && today.day() < d.day()))
        --age;
    return age < 0 ? 0 : age;
}
