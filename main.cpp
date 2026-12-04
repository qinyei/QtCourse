#include "db/database.h"
#include "ui/mainwindow.h"

#include <QApplication>
#include <QDir>
#include <QMessageBox>
#include <QStringList>
#include <QStyleFactory>

/**
 * 程序入口。
 *
 * 支持 --db=<路径> 指定数据库文件（默认：可执行文件同目录下的 hospital.db）。
 * 这个开关是特意留的：把路径指向一个不存在的盘符/只读目录，就能演示
 * 「数据库连接失败时的明确提示」这一异常场景（见实验报告的测试用例）。
 */
int main(int argc, char *argv[])
{
    QApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("医院诊疗系统"));

    // Windows 下 Fusion 风格配合下面的 QSS，跨机器外观一致
    app.setStyle(QStyleFactory::create(QStringLiteral("Fusion")));
    app.setStyleSheet(QStringLiteral(
        "QWidget{font-family:'Microsoft YaHei UI','Microsoft YaHei',sans-serif;font-size:13px;}"
        "QMainWindow,QDialog{background:#f7f9fc;}"
        "#pageHeader{background:#eef2f7;border-bottom:1px solid #d8dee7;}"
        "QLineEdit{border:1px solid #cbd4e0;border-radius:4px;padding:5px 8px;background:white;}"
        "QLineEdit:focus{border-color:#1f6feb;}"
        "QComboBox,QDateEdit,QSpinBox,QDoubleSpinBox{border:1px solid #cbd4e0;border-radius:4px;"
        "padding:4px 6px;background:white;min-height:22px;}"
        "QPushButton{border:1px solid #cbd4e0;border-radius:4px;padding:5px 14px;background:white;}"
        "QPushButton:hover{background:#f0f4fb;border-color:#1f6feb;}"
        "QTableView{background:white;border:1px solid #dfe4ea;gridline-color:#eef1f5;"
        "selection-background-color:#d7e6ff;selection-color:#10233f;}"
        "QHeaderView::section{background:#f2f5fa;border:none;border-right:1px solid #e4e8ee;"
        "border-bottom:1px solid #dfe4ea;padding:6px 8px;font-weight:600;color:#33475f;}"
        "QTableView::item{padding:4px 6px;}"));

    // ---- 解析 --db= ----
    QString dbPath = QDir(QCoreApplication::applicationDirPath())
                         .filePath(QStringLiteral("hospital.db"));
    const QStringList args = QCoreApplication::arguments();
    for (int i = 1; i < args.size(); ++i) {
        const QString a = args.at(i);
        if (a.startsWith(QStringLiteral("--db=")))
            dbPath = a.mid(5);
    }

    // ---- 连接数据库：失败必须给出明确提示（不能静默退出） ----
    if (!Database::open(dbPath)) {
        QMessageBox box;
        box.setIcon(QMessageBox::Critical);
        box.setWindowTitle(QStringLiteral("数据库连接失败"));
        box.setText(QStringLiteral("无法打开数据库，程序不能继续运行。"));
        box.setInformativeText(QStringLiteral(
            "数据库文件：%1\n\n错误信息：\n%2\n\n"
            "请检查：\n"
            "1) 路径所在磁盘是否存在、是否有写权限；\n"
            "2) Qt 的 QSQLITE 驱动是否随程序一起发布；\n"
            "3) 文件是否被其他进程独占。").arg(dbPath, Database::lastError()));
        box.setStandardButtons(QMessageBox::Close);
        box.exec();
        return 1;
    }

    MainWindow w;
    w.show();

    const int ret = app.exec();
    Database::close();
    return ret;
}
