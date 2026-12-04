#ifndef DATABASE_H
#define DATABASE_H

#include <QString>
#include <QSqlDatabase>

/**
 * 数据库连接的统一入口（单例式静态类）。
 *
 * 设计意图：
 *  - 视图层（View）永远不直接碰 QSqlDatabase，只通过本类与 QueryService 访问数据，
 *    实现实验要求的「数据处理与界面功能分离」。
 *  - open() 失败时把 QSqlError 原文保存下来，供界面弹出明确提示（实验要求：
 *    数据库连接失败应有明确提示）。
 */
class Database
{
public:
    // 打开（不存在则创建）SQLite 数据库，并保证表结构与初始数据就绪
    static bool open(const QString &filePath);
    static void close();

    static QString path()          { return s_path; }
    static QString lastError()     { return s_error; }
    static bool isOpen();

    // 驱动是否可用（QSQLITE 缺失时给出可读提示）
    static QStringList availableDrivers();

private:
    static bool createSchema(QSqlDatabase &db, QString *err);
    static bool seedData(QSqlDatabase &db, QString *err);
    static bool tableExists(QSqlDatabase &db, const QString &name);

    static QString s_path;
    static QString s_error;
};

#endif // DATABASE_H
