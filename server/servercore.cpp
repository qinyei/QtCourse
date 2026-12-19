#include "servercore.h"

#include "clienttask.h"
#include "chatprotocol.h"

#include <QHostAddress>
#include <QJsonDocument>
#include <QStringList>
#include <QThread>
#include <QTcpSocket>
#include <QJsonObject>
#include <QMutexLocker>
#include <QStringList>

/** 自定义 QTcpServer：把新连接的「裸描述符」直接交给线程池，而不是先建 QTcpSocket。 */
class ChatTcpServer : public QTcpServer
{
public:
    explicit ChatTcpServer(ServerCore *core) : m_core(core) {}
protected:
    void incomingConnection(qintptr socketDescriptor) override
    {
        m_core->acceptDescriptor(socketDescriptor);
    }
private:
    ServerCore *m_core;
};

ServerCore::ServerCore(QObject *parent)
    : QObject(parent)
{
    // 线程池：上限 16 个线程；任务结束自动回收
    m_pool.setMaxThreadCount(16);
    m_pool.setExpiryTimeout(30000);
}

ServerCore::~ServerCore()
{
    stop();
}

bool ServerCore::start(quint16 port, QString *err)
{
    if (m_server && m_server->isListening()) {
        if (err)
            *err = QStringLiteral("服务器已经在运行（端口 %1）。").arg(m_port);
        return false;
    }

    m_stopping.storeRelease(0);
    delete m_server;
    m_server = new ChatTcpServer(this);
    if (!m_server->listen(QHostAddress::Any, port)) {
        if (err)
            *err = QStringLiteral("无法监听端口 %1：%2").arg(port).arg(m_server->errorString());
        delete m_server;
        m_server = nullptr;
        return false;
    }
    m_port = m_server->serverPort();
    postLog(QStringLiteral("服务器已启动，正在监听端口 %1").arg(m_port));
    return true;
}

void ServerCore::stop()
{
    if (m_stopping.loadAcquire() != 0 && !m_server)
        return;

    m_stopping.storeRelease(1);
    if (m_server) {
        m_server->close();
        // 唤醒所有等待中的任务：它们每 20ms 检查一次 m_stopping 就会自己退出
        m_pool.waitForDone(3000);
        delete m_server;
        m_server = nullptr;
        postLog(QStringLiteral("服务器已停止"));
    }

    {
        QMutexLocker lock(&m_mutex);
        m_users.clear();
        m_tasks.clear();
    }
    emit onlineChanged(0, QStringList());
}

bool ServerCore::isListening() const
{
    return m_server && m_server->isListening();
}

void ServerCore::acceptDescriptor(qintptr socketDescriptor)
{
    // 规范做法：不在主线程先建 QTcpSocket 再「拆」描述符（那样 close()/析构会把描述符一起关掉），
    // 而是让 QTcpServer 子类在 incomingConnection() 里直接把裸描述符交过来。
    ClientTask *task = new ClientTask(socketDescriptor, this);
    task->setAutoDelete(true);
    {
        QMutexLocker lock(&m_mutex);
        m_tasks.insert(task);
    }
    postLog(QStringLiteral("新的用户连接上了"));
    m_pool.start(task);
}

bool ServerCore::registerUser(ClientTask *task, const QString &nickname, QString *err)
{
    QMutexLocker lock(&m_mutex);
    if (m_users.contains(nickname)) {
        if (err)
            *err = QStringLiteral("昵称「%1」已被占用，请换一个。").arg(nickname);
        return false;
    }
    m_users.insert(nickname, task);
    const int count = m_users.size();
    const QStringList list = m_users.keys();
    lock.unlock();
    // 加入成功后立刻刷新界面上的「在线 N 人」（离开时在 unregisterUser 里同样会刷新）
    emit onlineChanged(count, list);
    return true;
}

void ServerCore::unregisterUser(ClientTask *task)
{
    const QString nick = task->nickname();
    if (nick.isEmpty())
        return;

    {
        QMutexLocker lock(&m_mutex);
        if (m_users.value(nick) == task)
            m_users.remove(nick);
    }

    postLog(QStringLiteral("用户离开：%1").arg(nick));
    broadcast(ChatProto::leaveUser(nick));
    broadcast(ChatProto::userList(userList()));

    emit onlineChanged(m_users.size(), userList());
}

void ServerCore::taskFinished(ClientTask *task)
{
    QMutexLocker lock(&m_mutex);
    m_tasks.remove(task);
}

void ServerCore::broadcast(const QByteArray &packet, ClientTask *exclude)
{
    QList<ClientTask *> targets;
    {
        QMutexLocker lock(&m_mutex);
        targets = m_users.values();
    }

    const QString text = QString::fromUtf8(packet).trimmed();
    postLog(QStringLiteral("broadcast received"));
    for (ClientTask *t : targets) {
        if (t == exclude)
            continue;
        t->enqueue(packet);
        postLog(QStringLiteral("Sending to %1 - %2").arg(t->nickname(), text));
    }
}

bool ServerCore::sendToUser(const QString &nickname, const QByteArray &packet)
{
    ClientTask *t = nullptr;
    {
        QMutexLocker lock(&m_mutex);
        t = m_users.value(nickname, nullptr);
    }
    if (!t)
        return false;
    t->enqueue(packet);
    postLog(QStringLiteral("Sending to %1 - %2")
                .arg(nickname, QString::fromUtf8(packet).trimmed()));
    return true;
}

QStringList ServerCore::userList() const
{
    QMutexLocker lock(&m_mutex);
    QStringList list = m_users.keys();
    list.sort();
    return list;
}

int ServerCore::clientCount() const
{
    QMutexLocker lock(&m_mutex);
    return m_users.size();
}

void ServerCore::postLog(const QString &line)
{
    emit logMessage(line);
}

void ServerCore::postJson(const QByteArray &packet)
{
    const QString text = QString::fromUtf8(packet).trimmed();
    QJsonObject obj;
    if (ChatProto::decode(text.toUtf8(), &obj))
        emit logMessage(QStringLiteral("JSON received %1")
                            .arg(QString::fromUtf8(
                                     QJsonDocument(obj).toJson(QJsonDocument::Indented)).trimmed()));
    else
        emit logMessage(QStringLiteral("JSON received (非法) %1").arg(text));
}
