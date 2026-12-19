#include "serverwindow.h"

#include <QApplication>
#include <QStyleFactory>
#include <QStringList>

int main(int argc, char *argv[])
{
    QApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("聊天室服务器"));
    app.setStyle(QStyleFactory::create(QStringLiteral("Fusion")));
    app.setStyleSheet(QStringLiteral(
        "QWidget{font-family:'Microsoft YaHei UI','Microsoft YaHei',sans-serif;font-size:13px;}"
        "QMainWindow,QWidget{background:#f7f9fc;}"
        "QLineEdit,QSpinBox,QPlainTextEdit,QListWidget,QTextBrowser{background:white;}"));

    int winX = -1, winY = -1, winW = 0, winH = 0;
    const QStringList args = QCoreApplication::arguments();
    for (int i = 1; i < args.size(); ++i) {
        const QString a = args.at(i);
        if (a.startsWith(QStringLiteral("--x="))) winX = a.mid(4).toInt();
        else if (a.startsWith(QStringLiteral("--y="))) winY = a.mid(4).toInt();
        else if (a.startsWith(QStringLiteral("--w="))) winW = a.mid(4).toInt();
        else if (a.startsWith(QStringLiteral("--h="))) winH = a.mid(4).toInt();
    }

    ServerWindow w;
    if (winW > 0 && winH > 0)
        w.resize(winW, winH);
    if (winX >= 0 && winY >= 0)
        w.move(winX, winY);
    w.show();
    return app.exec();
}
