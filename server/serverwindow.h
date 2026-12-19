#ifndef SERVERWINDOW_H
#define SERVERWINDOW_H

#include <QWidget>

class QPlainTextEdit;
class QSpinBox;
class QPushButton;
class QLabel;
class ServerCore;

/**
 * 服务器页面（参考指导书截图）：上面一行端口 + 启动/停止 + 在线人数，
 * 下面是「服务器日志」文本框，所有收发与 JSON 都打在日志里。
 */
class ServerWindow : public QWidget
{
    Q_OBJECT
public:
    explicit ServerWindow(QWidget *parent = nullptr);

private slots:
    void onToggleServer();
    void onLog(const QString &line);
    void onOnlineChanged(int count, const QStringList &users);

private:
    ServerCore    *m_core = nullptr;
    QSpinBox      *m_portSpin = nullptr;
    QPushButton   *m_toggleBtn = nullptr;
    QLabel        *m_onlineLabel = nullptr;
    QPlainTextEdit *m_logView = nullptr;
    bool           m_running = false;
};

#endif // SERVERWINDOW_H
