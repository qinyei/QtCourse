#include "clientwindow.h"

#include <QCoreApplication>

#include "chatprotocol.h"

#include <QDateTime>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QStackedWidget>
#include <QTcpSocket>
#include <QTextBrowser>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>
#include <QFile>

static const char *kStudentName = "廖鑫宇";
static const char *kStudentId   = "2024414290321";

ClientWindow::ClientWindow(const QString &ip, const QString &port,
                           const QString &nick, QWidget *parent)
    : QWidget(parent)
{
    m_host = ip.isEmpty() ? QStringLiteral("127.0.0.1") : ip;
    m_port = quint16(port.toUShort() > 0 ? port.toUShort() : 12345);

    setWindowTitle(QStringLiteral("聊天室客户端 —— %1 %2")
                       .arg(QString::fromUtf8(kStudentName), QString::fromUtf8(kStudentId)));
    resize(820, 620);

    buildUi();

    m_socket = new QTcpSocket(this);
    connect(m_socket, &QTcpSocket::connected, this, &ClientWindow::onConnected);
    connect(m_socket, &QTcpSocket::disconnected, this, &ClientWindow::onDisconnected);
    connect(m_socket, &QTcpSocket::readyRead, this, &ClientWindow::onReadyRead);
    connect(m_socket, QOverload<QAbstractSocket::SocketError>::of(&QAbstractSocket::error),
            this, &ClientWindow::onError);

    if (nick.isEmpty())
        m_nickEdit->setText(QStringLiteral("wliu"));
    else
        m_nickEdit->setText(nick);
}

void ClientWindow::buildUi()
{
    QVBoxLayout *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // 顶部横幅（参考指导书界面：绿色的「XXX的聊天室（学号）」）
    QLabel *banner = new QLabel(
        QStringLiteral("      %1的聊天室（%2）")
            .arg(QString::fromUtf8(kStudentName), QString::fromUtf8(kStudentId)), this);
    banner->setFixedHeight(46);
    banner->setStyleSheet(QStringLiteral(
        "background:#0b8a6a;color:white;font-size:20px;font-weight:700;padding-left:10px;"));
    root->addWidget(banner);

    m_stack = new QStackedWidget(this);
    root->addWidget(m_stack, 1);

    // ------------------------------ 第 0 页：登录页
    QWidget *loginPage = new QWidget(this);
    {
        QVBoxLayout *lp = new QVBoxLayout(loginPage);
        lp->addStretch(1);

        QWidget *box = new QWidget(loginPage);
        box->setFixedWidth(400);
        QVBoxLayout *bl = new QVBoxLayout(box);
        bl->setSpacing(10);

        QHBoxLayout *r1 = new QHBoxLayout;
        QLabel *l1 = new QLabel(QStringLiteral("服务器IP地址："), box);
        l1->setFixedWidth(110);
        m_ipEdit = new QLineEdit(box);
        m_ipEdit->setText(m_host);
        r1->addWidget(l1);
        r1->addWidget(m_ipEdit);
        bl->addLayout(r1);

        QHBoxLayout *r1b = new QHBoxLayout;
        QLabel *l1b = new QLabel(QStringLiteral("服务器端口："), box);
        l1b->setFixedWidth(110);
        QLineEdit *portEdit = new QLineEdit(box);
        portEdit->setText(QString::number(m_port));
        portEdit->setObjectName(QStringLiteral("portEdit"));
        r1b->addWidget(l1b);
        r1b->addWidget(portEdit);
        bl->addLayout(r1b);

        QHBoxLayout *r2 = new QHBoxLayout;
        QLabel *l2 = new QLabel(QStringLiteral("昵             称："), box);
        l2->setFixedWidth(110);
        m_nickEdit = new QLineEdit(box);
        r2->addWidget(l2);
        r2->addWidget(m_nickEdit);
        bl->addLayout(r2);

        m_loginBtn = new QPushButton(QStringLiteral("登录聊天室"), box);
        m_loginBtn->setMinimumHeight(34);
        m_loginBtn->setDefault(true);
        m_loginBtn->setStyleSheet(QStringLiteral(
            "QPushButton{background:#1f6feb;color:white;border:none;border-radius:4px;font-weight:600;}"
            "QPushButton:hover{background:#1857c4;}"));
        bl->addWidget(m_loginBtn);

        m_loginHint = new QLabel(box);
        m_loginHint->setStyleSheet(QStringLiteral("color:#c62828;font-weight:600;"));
        m_loginHint->setWordWrap(true);
        m_loginHint->hide();
        bl->addWidget(m_loginHint);

        lp->addWidget(box, 0, Qt::AlignHCenter);
        lp->addStretch(1);
    }
    m_stack->addWidget(loginPage);

    // ------------------------------ 第 1 页：聊天页
    QWidget *chatPage = new QWidget(this);
    {
        QVBoxLayout *cp = new QVBoxLayout(chatPage);
        cp->setContentsMargins(8, 8, 8, 8);
        cp->setSpacing(6);

        QHBoxLayout *mid = new QHBoxLayout;
        m_msgView = new QTextBrowser(chatPage);
        m_msgView->setStyleSheet(QStringLiteral(
            "QTextBrowser{border:1px solid #b9c6d6;background:white;font-size:13px;}"));
        m_msgView->setOpenLinks(false);
        mid->addWidget(m_msgView, 1);

        m_userList = new QListWidget(chatPage);
        m_userList->setFixedWidth(180);
        m_userList->setStyleSheet(QStringLiteral(
            "QListWidget{border:1px solid #b9c6d6;background:white;font-size:13px;}"));
        mid->addWidget(m_userList);
        cp->addLayout(mid, 1);

        QHBoxLayout *bottom = new QHBoxLayout;
        bottom->setSpacing(6);
        m_input = new QLineEdit(chatPage);
        m_input->setPlaceholderText(QStringLiteral("输入消息，回车或点「发送」；在右侧点一个用户可私聊"));
        bottom->addWidget(m_input, 1);

        m_sendBtn = new QPushButton(QStringLiteral("发送"), chatPage);
        m_sendBtn->setFixedWidth(64);
        m_quitBtn = new QPushButton(QStringLiteral("退出"), chatPage);
        m_quitBtn->setFixedWidth(64);
        bottom->addWidget(m_sendBtn);
        bottom->addWidget(m_quitBtn);
        cp->addLayout(bottom);

        m_tipLabel = new QLabel(QStringLiteral("未登录"), chatPage);
        m_tipLabel->setStyleSheet(QStringLiteral("color:#7a8899;font-size:12px;"));
        cp->addWidget(m_tipLabel);
    }
    m_stack->addWidget(chatPage);
    m_stack->setCurrentIndex(0);

    connect(m_loginBtn, &QPushButton::clicked, this, &ClientWindow::onLoginClicked);
    connect(m_nickEdit, &QLineEdit::returnPressed, this, &ClientWindow::onLoginClicked);
    connect(m_sendBtn, &QPushButton::clicked, this, &ClientWindow::onSendClicked);
    connect(m_quitBtn, &QPushButton::clicked, this, &ClientWindow::onQuitClicked);
    connect(m_input, &QLineEdit::returnPressed, this, &ClientWindow::onSendClicked);
}

// ------------------------------------------------------------------ 连接
void ClientWindow::onLoginClicked()
{
    if (m_connecting || m_loggedIn)
        return;

    m_loginHint->hide();

    const QString ip = m_ipEdit->text().trimmed();
    const QString nick = m_nickEdit->text().trimmed();
    QLineEdit *portEdit = findChild<QLineEdit *>(QStringLiteral("portEdit"));

    if (ip.isEmpty()) {
        m_loginHint->setText(QStringLiteral("请填写服务器 IP 地址。"));
        m_loginHint->show();
        return;
    }
    if (nick.isEmpty()) {
        m_loginHint->setText(QStringLiteral("昵称不能为空。"));
        m_loginHint->show();
        return;
    }
    if (portEdit) {
        bool ok = false;
        const uint p = portEdit->text().trimmed().toUInt(&ok);
        if (!ok || p == 0 || p > 65535) {
            m_loginHint->setText(QStringLiteral("端口号不合法（应为 1~65535）。"));
            m_loginHint->show();
            return;
        }
        m_port = quint16(p);
    }

    m_host = ip;
    m_nick = nick;
    m_connecting = true;
    m_loginBtn->setEnabled(false);
    m_socket->abort();
    m_socket->connectToHost(m_host, m_port);

    // 3 秒连不上就放弃并提示（不能让用户一直干等）
    QTimer::singleShot(3000, this, &ClientWindow::onConnectTimeout);
}

void ClientWindow::onConnectTimeout()
{
    if (m_connecting && m_socket->state() != QAbstractSocket::ConnectedState) {
        m_connecting = false;
        m_loginBtn->setEnabled(true);
        m_socket->abort();
        m_loginHint->setText(QStringLiteral("连接超时：%1:%2 没有响应，请确认服务器已启动。")
                                 .arg(m_host).arg(m_port));
        m_loginHint->show();
    }
}

void ClientWindow::onConnected()
{
    m_connecting = false;
    m_loginBtn->setEnabled(true);
    m_buffer.clear();
    m_loggedIn = true;

    // 登录：一条 login 报文（服务器核对昵称并广播在线列表）
    m_socket->write(ChatProto::login(m_nick));
    m_socket->flush();

    m_stack->setCurrentIndex(1);
    if (m_geoDump) {
        QTimer::singleShot(300, this, [this]() {
            QFile f(QCoreApplication::applicationDirPath() + "/geo.txt");
            if (f.open(QIODevice::WriteOnly))
                f.write(geoDump().toUtf8());
        });
    }
    m_tipLabel->setText(QStringLiteral("已以「%1」登录（%2:%3）").arg(m_nick, m_host).arg(m_port));
    m_msgView->clear();
    m_userList->clear();
    m_input->setFocus();
}

void ClientWindow::onError(const QAbstractSocket::SocketError)
{
    const QString msg = m_socket->errorString();
    if (m_connecting) {
        m_connecting = false;
        m_loginBtn->setEnabled(true);
        m_loginHint->setText(QStringLiteral("连接失败：%1").arg(msg));
        m_loginHint->show();
        return;
    }
    if (m_loggedIn) {
        // 服务器被动断开（停止服务/网络异常）
        goLogin(QStringLiteral("与服务器的连接已断开：%1").arg(msg));
    }
}

void ClientWindow::onDisconnected()
{
    if (m_loggedIn) {
        goLogin(QStringLiteral("服务器已关闭或连接被断开，请重新登录。"));
    }
}

void ClientWindow::goLogin(const QString &reason)
{
    m_loggedIn = false;
    m_connecting = false;
    m_buffer.clear();
    m_stack->setCurrentIndex(0);
    m_loginBtn->setEnabled(true);
    m_loginHint->setText(reason);
    m_loginHint->show();
    m_msgView->clear();
    m_userList->clear();

    QMessageBox::information(this, QStringLiteral("连接已断开"), reason);
}

// ------------------------------------------------------------------ 收消息
void ClientWindow::onReadyRead()
{
    m_buffer.append(m_socket->readAll());

    for (;;) {
        const int nl = m_buffer.indexOf('\n');
        if (nl < 0)
            break;
        const QByteArray line = m_buffer.left(nl).trimmed();
        m_buffer.remove(0, nl + 1);
        if (!line.isEmpty())
            handleFrame(line);
    }
}

void ClientWindow::handleFrame(const QByteArray &line)
{
    QJsonObject obj;
    if (!ChatProto::decode(line, &obj)) {
        appendLine(QStringLiteral("<span style='color:#c62828;'>[无法解析] %1</span>")
                       .arg(QString::fromUtf8(line).toHtmlEscaped()));
        return;
    }

    const QString type = ChatProto::typeOf(obj);

    if (type == QStringLiteral("userlist")) {
        applyUserList(ChatProto::arrayToStringList(obj.value(QStringLiteral("userlist"))));
        return;
    }

    if (type == QStringLiteral("message")) {
        const QString sender = obj.value(QStringLiteral("sender")).toString();
        const QString text = obj.value(QStringLiteral("text")).toString();
        appendLine(QStringLiteral("<b>%1</b> : %2")
                       .arg(sender.toHtmlEscaped(), text.toHtmlEscaped()));
        return;
    }

    if (type == QStringLiteral("private")) {
        const QString sender = obj.value(QStringLiteral("sender")).toString();
        const QString to = obj.value(QStringLiteral("to")).toString();
        const QString text = obj.value(QStringLiteral("text")).toString();
        appendLine(QStringLiteral("<span style='color:#8e44ad;'>[私聊] %1 → %2 : %3</span>")
                       .arg(sender.toHtmlEscaped(), to.toHtmlEscaped(), text.toHtmlEscaped()));
        return;
    }

    if (type == QStringLiteral("newuser")) {
        appendLine(QStringLiteral("<span style='color:#7a8899;'>· %1 加入了聊天室</span>")
                       .arg(obj.value(QStringLiteral("username")).toString().toHtmlEscaped()));
        return;
    }

    if (type == QStringLiteral("leave")) {
        appendLine(QStringLiteral("<span style='color:#7a8899;'>· %1 离开了聊天室</span>")
                       .arg(obj.value(QStringLiteral("username")).toString().toHtmlEscaped()));
        return;
    }

    if (type == QStringLiteral("system")) {
        appendLine(QStringLiteral("<span style='color:#7a8899;'>· %1</span>")
                       .arg(obj.value(QStringLiteral("text")).toString().toHtmlEscaped()));
        return;
    }

    if (type == QStringLiteral("error")) {
        const QString text = obj.value(QStringLiteral("text")).toString();
        appendLine(QStringLiteral("<span style='color:#c62828;'>[服务器] %1</span>")
                       .arg(text.toHtmlEscaped()));
        // 登录阶段被拒绝（昵称占用等）：退回登录页并说明原因（标题不要写成「连接已断开」）
        if (!m_nick.isEmpty() && m_userList->count() == 0) {
            m_loggedIn = false;
            m_connecting = false;
            m_stack->setCurrentIndex(0);
            m_loginBtn->setEnabled(true);
            m_loginHint->setText(text);
            m_loginHint->show();
            QMessageBox::warning(this, QStringLiteral("登录被拒绝"), text);
        }
        return;
    }
}

void ClientWindow::applyUserList(const QStringList &users)
{
    const QString current = m_userList->currentItem() ? m_userList->currentItem()->text().section(
                                 QStringLiteral("（"), 0, 0) : QString();

    m_userList->blockSignals(true);
    m_userList->clear();
    for (const QString &u : users) {
        if (u == m_nick)
            m_userList->addItem(u + QStringLiteral("（我）"));
        else
            m_userList->addItem(u);
    }
    m_userList->blockSignals(false);

    if (!current.isEmpty()) {
        for (int i = 0; i < m_userList->count(); ++i) {
            if (m_userList->item(i)->text().section(QStringLiteral("（"), 0, 0) == current) {
                m_userList->setCurrentRow(i);
                break;
            }
        }
    }

    m_tipLabel->setText(QStringLiteral("已以「%1」登录（%2:%3）　在线 %4 人")
                            .arg(m_nick, m_host).arg(m_port).arg(users.size()));
}

void ClientWindow::appendLine(const QString &html)
{
    const QString ts = QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss"));
    m_msgView->append(QStringLiteral("<span style='color:#a0a8b4;'>%1</span> %2").arg(ts, html));
}

// ------------------------------------------------------------------ 发消息
void ClientWindow::onSendClicked()
{
    const QString text = m_input->text().trimmed();
    if (text.isEmpty())
        return;

    if (!m_loggedIn || m_socket->state() != QAbstractSocket::ConnectedState) {
        appendLine(QStringLiteral("<span style='color:#c62828;'>当前未连接服务器，消息没有发出去。</span>"));
        return;
    }

    // 右侧列表里选中了某个人 = 私聊（选做）；没选 = 广播
    QString target;
    if (m_userList->currentItem())
        target = m_userList->currentItem()->text().section(QStringLiteral("（"), 0, 0);

    if (!target.isEmpty() && target != m_nick) {
        m_socket->write(ChatProto::privateMessage(m_nick, target, text));
    } else {
        m_socket->write(ChatProto::message(m_nick, text));
    }
    m_socket->flush();

    m_input->clear();
    m_input->setFocus();
}

void ClientWindow::onQuitClicked()
{
    if (m_socket->state() == QAbstractSocket::ConnectedState) {
        m_socket->disconnectFromHost();
        if (m_socket->state() != QAbstractSocket::UnconnectedState)
            m_socket->waitForDisconnected(500);
    }
    m_loggedIn = false;
    m_stack->setCurrentIndex(0);
    m_loginHint->setText(QStringLiteral("已退出聊天室。"));
    m_loginHint->show();
}

QString ClientWindow::geoDump() const
{
    auto line = [](const QString &name, const QWidget *w) {
        const QPoint p = w->mapToGlobal(QPoint(0, 0));
        return QStringLiteral("%1 x=%2 y=%3 w=%4 h=%5")
            .arg(name).arg(p.x()).arg(p.y()).arg(w->width()).arg(w->height());
    };
    QStringList out;
    out << line(QStringLiteral("window"), this)
        << line(QStringLiteral("input"), m_input)
        << line(QStringLiteral("send"), m_sendBtn)
        << line(QStringLiteral("quit"), m_quitBtn)
        << line(QStringLiteral("userlist"), m_userList)
        << line(QStringLiteral("msgview"), m_msgView)
        << line(QStringLiteral("loginBtn"), m_loginBtn)
        << line(QStringLiteral("nickEdit"), m_nickEdit);
    return out.join(QChar(10));
}
