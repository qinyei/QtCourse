#ifndef CLIENTWINDOW_H
#define CLIENTWINDOW_H

#include <QAbstractSocket>
#include <QByteArray>
#include <QWidget>

class QLineEdit;
class QTextBrowser;
class QListWidget;
class QPushButton;
class QStackedWidget;
class QLabel;
class QTcpSocket;

/**
 * 客户端：两页（登录页 / 聊天页），用 QStackedWidget 切换。
 *
 * 线程说明：客户端 socket 用「异步信号槽」方式工作（readyRead / connected / disconnected），
 * 主线程从不调用会阻塞的 waitForXxx，所以收消息和界面刷新不会卡住界面。
 */
class ClientWindow : public QWidget
{
    Q_OBJECT
public:
    explicit ClientWindow(const QString &ip, const QString &port,
                          const QString &nick, QWidget *parent = nullptr);

    // 调试用：把关键控件的全局坐标/尺寸吐出来（--geo 时写到 geo.txt）
    QString geoDump() const;
    void setGeoDump(bool on) { m_geoDump = on; }

private slots:
    void onLoginClicked();
    void onConnected();
    void onDisconnected();
    void onError(const QAbstractSocket::SocketError err);
    void onReadyRead();
    void onSendClicked();
    void onQuitClicked();
    void onConnectTimeout();

private:
    void buildUi();
    void handleFrame(const QByteArray &line);
    void appendLine(const QString &html);
    void applyUserList(const QStringList &users);
    void goLogin(const QString &reason);

    QTcpSocket  *m_socket = nullptr;
    QStackedWidget *m_stack = nullptr;

    // 登录页
    QLineEdit   *m_ipEdit = nullptr;
    QLineEdit   *m_nickEdit = nullptr;
    QPushButton *m_loginBtn = nullptr;
    QLabel      *m_loginHint = nullptr;

    // 聊天页
    QTextBrowser *m_msgView = nullptr;
    QListWidget  *m_userList = nullptr;
    QLineEdit    *m_input = nullptr;
    QPushButton  *m_sendBtn = nullptr;
    QPushButton  *m_quitBtn = nullptr;
    QLabel       *m_tipLabel = nullptr;

    QByteArray   m_buffer;
    QString      m_nick;
    QString      m_host;
    quint16      m_port = 12345;
    bool         m_loggedIn = false;
    bool         m_connecting = false;
    bool         m_geoDump = false;
};

#endif // CLIENTWINDOW_H
