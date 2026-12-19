#include "clientwindow.h"

#include <QApplication>
#include <QStringList>
#include <QStyleFactory>
#include <QFile>
#include <QTimer>

int main(int argc, char *argv[])
{
    QApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("聊天室客户端"));
    app.setStyle(QStyleFactory::create(QStringLiteral("Fusion")));
    app.setStyleSheet(QStringLiteral(
        "QWidget{font-family:'Microsoft YaHei UI','Microsoft YaHei',sans-serif;font-size:13px;}"
        "QWidget{background:#f7f9fc;}"
        "QLineEdit{border:1px solid #cbd4e0;border-radius:4px;padding:5px 8px;background:white;}"
        "QLineEdit:focus{border-color:#1f6feb;}"
        "QPushButton{border:1px solid #cbd4e0;border-radius:4px;padding:5px 14px;background:white;}"
        "QPushButton:hover{background:#f0f4fb;border-color:#1f6feb;}"));

    // 可选启动参数：--ip=127.0.0.1 --port=12345 --nick=wliu（演示时省得每次手敲）
    QString ip, port, nick;
    int winX = -1, winY = -1, winW = 0, winH = 0;
    const QStringList args = QCoreApplication::arguments();
    for (int i = 1; i < args.size(); ++i) {
        const QString a = args.at(i);
        if (a.startsWith(QStringLiteral("--ip=")))   ip = a.mid(5);
        else if (a.startsWith(QStringLiteral("--port="))) port = a.mid(7);
        else if (a.startsWith(QStringLiteral("--nick="))) nick = a.mid(7);
        else if (a.startsWith(QStringLiteral("--x="))) winX = a.mid(4).toInt();
        else if (a.startsWith(QStringLiteral("--y="))) winY = a.mid(4).toInt();
        else if (a.startsWith(QStringLiteral("--w="))) winW = a.mid(4).toInt();
        else if (a.startsWith(QStringLiteral("--h="))) winH = a.mid(4).toInt();
    }

    bool dumpGeo = false;
    for (int i = 1; i < args.size(); ++i)
        if (args.at(i) == QStringLiteral("--geo"))
            dumpGeo = true;

    ClientWindow w(ip, port, nick);
    w.setGeoDump(dumpGeo);
    if (winW > 0 && winH > 0)
        w.resize(winW, winH);
    if (winX >= 0 && winY >= 0)
        w.move(winX, winY);
    w.show();

    if (dumpGeo) {
        QTimer::singleShot(600, [&w]() {
            QFile f(QCoreApplication::applicationDirPath() + "/geo.txt");
            if (f.open(QIODevice::WriteOnly)) {
                f.write(w.geoDump().toUtf8());
            }
        });
    }

    return app.exec();
}
