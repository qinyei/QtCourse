#include "database.h"

#include <QDir>
#include <QFileInfo>
#include <QSqlError>
#include <QSqlQuery>
#include <QStringList>
#include <QVariant>

QString Database::s_path;
QString Database::s_error;

QStringList Database::availableDrivers()
{
    return QSqlDatabase::drivers();
}

bool Database::isOpen()
{
    if (!QSqlDatabase::contains(QStringLiteral("app_conn")))
        return false;
    return QSqlDatabase::database(QStringLiteral("app_conn")).isOpen();
}

bool Database::tableExists(QSqlDatabase &db, const QString &name)
{
    QSqlQuery q(db);
    if (!q.exec(QStringLiteral("SELECT name FROM sqlite_master "
                               "WHERE type='table' AND name='%1'").arg(name)))
        return false;
    return q.next();
}

bool Database::open(const QString &filePath)
{
    s_error.clear();
    s_path = filePath;

    const QString connName = QStringLiteral("app_conn");
    if (QSqlDatabase::contains(connName)) {
        QSqlDatabase old = QSqlDatabase::database(connName, false);
        if (old.isOpen())
            old.close();
        QSqlDatabase::removeDatabase(connName);
    }

    if (!QSqlDatabase::isDriverAvailable(QStringLiteral("QSQLITE"))) {
        s_error = QStringLiteral("Qt 未加载 QSQLITE 驱动。已发现的驱动：%1")
                      .arg(availableDrivers().join(QStringLiteral(", ")));
        return false;
    }

    // 目标目录不存在时尝试创建（连接失败要给明确原因，而不是静默失败）
    const QFileInfo fi(filePath);
    QDir dir = fi.absoluteDir();
    if (!dir.exists() && !dir.mkpath(QStringLiteral("."))) {
        s_error = QStringLiteral("无法创建数据库目录：%1").arg(dir.absolutePath());
        return false;
    }

    QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), connName);
    db.setDatabaseName(filePath);
    if (!db.open()) {
        s_error = db.lastError().text();
        return false;
    }
    s_path = fi.absoluteFilePath();

    // 外键约束在 SQLite 中默认关闭，必须每连接显式打开
    QSqlQuery pragma(db);
    pragma.exec(QStringLiteral("PRAGMA foreign_keys = ON"));

    QString err;
    if (!createSchema(db, &err)) {
        s_error = err;
        db.close();
        return false;
    }
    if (!seedData(db, &err)) {
        s_error = err;
        db.close();
        return false;
    }
    return true;
}

void Database::close()
{
    const QString connName = QStringLiteral("app_conn");
    if (QSqlDatabase::contains(connName)) {
        {
            QSqlDatabase db = QSqlDatabase::database(connName, false);
            if (db.isOpen())
                db.close();
        }
        QSqlDatabase::removeDatabase(connName);
    }
}

bool Database::createSchema(QSqlDatabase &db, QString *err)
{
    // 参考实验指导书给出的 Patient / History / User / Doctor / Department 结构，
    // 并按 SQLite 的存储类型与实验需要做了调整（新增主键关联、唯一约束、检查约束）。
    const QStringList ddl = QStringList()
        << QStringLiteral(
               "CREATE TABLE IF NOT EXISTS Department ("
               "  ID       TEXT PRIMARY KEY,"
               "  NAME     TEXT NOT NULL UNIQUE,"
               "  LOCATION TEXT,"
               "  PHONE    TEXT"
               ")")

        << QStringLiteral(
               "CREATE TABLE IF NOT EXISTS Doctor ("
               "  ID            TEXT PRIMARY KEY,"
               "  EMPLOYEENO    TEXT NOT NULL UNIQUE,"
               "  NAME          TEXT NOT NULL,"
               "  SEX           INTEGER NOT NULL DEFAULT 1 CHECK (SEX IN (1,2)),"
               "  TITLE         TEXT,"
               "  DEPARTMENT_ID TEXT REFERENCES Department(ID),"
               "  PHONE         TEXT"
               ")")

        << QStringLiteral(
               "CREATE TABLE IF NOT EXISTS User ("
               "  ID                TEXT PRIMARY KEY,"
               "  FULLNAME          TEXT NOT NULL,"
               "  USERNAME          TEXT NOT NULL UNIQUE,"
               "  PASSWORD          TEXT NOT NULL,"
               "  ROLE              TEXT NOT NULL DEFAULT 'doctor',"
               "  CREATEDTIMESTAMP  TEXT NOT NULL DEFAULT (datetime('now','localtime'))"
               ")")

        << QStringLiteral(
               "CREATE TABLE IF NOT EXISTS Patient ("
               "  ID               TEXT PRIMARY KEY,"
               "  ID_CARD          TEXT NOT NULL UNIQUE,"
               "  NAME             TEXT NOT NULL,"
               "  SEX              INTEGER NOT NULL CHECK (SEX IN (1,2)),"
               "  DOB              TEXT,"
               "  HEIGHT           REAL,"
               "  WEIGHT           REAL,"
               "  MOBILEPHONE      TEXT,"
               "  AGE              INTEGER,"
               "  DOCTOR_ID        TEXT REFERENCES Doctor(ID),"
               "  CREATEDTIMESTAMP TEXT NOT NULL DEFAULT (datetime('now','localtime'))"
               ")")

        << QStringLiteral(
               "CREATE TABLE IF NOT EXISTS History ("
               "  ID        INTEGER PRIMARY KEY AUTOINCREMENT,"
               "  USER_ID   TEXT,"
               "  USERNAME  TEXT,"
               "  EVENT     TEXT NOT NULL,"
               "  TIMESTAMP TEXT NOT NULL DEFAULT (datetime('now','localtime'))"
               ")")

        // 常用查询走索引（患者按姓名/身份证/手机号检索）
        << QStringLiteral("CREATE INDEX IF NOT EXISTS idx_patient_name ON Patient(NAME)")
        << QStringLiteral("CREATE INDEX IF NOT EXISTS idx_patient_idcard ON Patient(ID_CARD)")
        << QStringLiteral("CREATE INDEX IF NOT EXISTS idx_history_ts ON History(TIMESTAMP)");

    for (const QString &sql : ddl) {
        QSqlQuery q(db);
        if (!q.exec(sql)) {
            if (err)
                *err = QStringLiteral("建表失败：%1\nSQL: %2")
                           .arg(q.lastError().text(), sql);
            return false;
        }
    }
    return true;
}

bool Database::seedData(QSqlDatabase &db, QString *err)
{
    // 只在空库时写入演示数据，重复启动不会重复插入
    QSqlQuery check(db);
    if (check.exec(QStringLiteral("SELECT COUNT(*) FROM User")) && check.next()) {
        if (check.value(0).toInt() > 0)
            return true;
    }

    struct Row { const char *sql; };
    const QList<QString> seeds = QList<QString>()
        // 科室
        << QStringLiteral("INSERT INTO Department(ID,NAME,LOCATION,PHONE) VALUES"
                          "('D001','内科','门诊楼2层','0769-22861001'),"
                          "('D002','外科','门诊楼3层','0769-22861002'),"
                          "('D003','儿科','门诊楼1层','0769-22861003'),"
                          "('D004','骨科','住院部5层','0769-22861004')")
        // 医生
        << QStringLiteral("INSERT INTO Doctor(ID,EMPLOYEENO,NAME,SEX,TITLE,DEPARTMENT_ID,PHONE) VALUES"
                          "('DC01','E1001','张伟',1,'主任医师','D001','13800000001'),"
                          "('DC02','E1002','李静',2,'副主任医师','D003','13800000002'),"
                          "('DC03','E1003','王强',1,'主治医师','D002','13800000003'),"
                          "('DC04','E1004','赵敏',2,'住院医师','D004','13800000004')")
        // 用户（演示用明文口令，正式系统应加盐哈希，见实验总结）
        << QStringLiteral("INSERT INTO User(ID,FULLNAME,USERNAME,PASSWORD,ROLE) VALUES"
                          "('U001','系统管理员','admin','123456','admin'),"
                          "('U002','张伟','doctor01','123456','doctor')")
        // 患者
        << QStringLiteral("INSERT INTO Patient(ID,ID_CARD,NAME,SEX,DOB,HEIGHT,WEIGHT,"
                          "MOBILEPHONE,AGE,DOCTOR_ID,CREATEDTIMESTAMP) VALUES"
                          "('P0001','441900199003071234','陈志强',1,'1990-03-07',175.5,72.0,'13900000001',34,'DC01','2026-11-01 09:12:00'),"
                          "('P0002','441900199512180026','林淑仪',2,'1995-12-18',162.0,53.5,'13900000002',30,'DC01','2026-11-01 09:20:00'),"
                          "('P0003','441900200108204517','黄俊杰',1,'2001-08-20',180.0,68.0,'13900000003',24,'DC03','2026-11-01 10:02:00'),"
                          "('P0004','441900200703112042','吴嘉怡',2,'2007-03-11',155.0,45.0,'13900000004',18,'DC02','2026-11-02 08:45:00'),"
                          "('P0005','441900198806253311','周建华',1,'1988-06-25',170.0,80.5,'13900000005',37,'DC04','2026-11-02 14:11:00'),"
                          "('P0006','441900196504302238','何秀兰',2,'1965-04-30',158.0,59.0,'13900000006',60,'DC01','2026-11-03 09:05:00'),"
                          "('P0007','441900199909091519','梁文博',1,'1999-09-09',172.0,65.0,'13900000007',26,'DC03','2026-11-03 15:30:00'),"
                          "('P0008','441900201406157724','苏琳琳',2,'2014-06-15',148.0,38.5,'13900000008',11,'DC02','2026-11-03 16:08:00')");

    for (const QString &sql : seeds) {
        QSqlQuery q(db);
        if (!q.exec(sql)) {
            if (err)
                *err = QStringLiteral("初始化数据失败：%1").arg(q.lastError().text());
            return false;
        }
    }
    return true;
}
