#include "clienttask.h"

#include "chatprotocol.h"
#include "servercore.h"

#include <QJsonObject>
#include <QMutexLocker>
#include <QTcpSocket>
#include <QThread>

ClientTask::ClientTask(qintptr socketDescriptor, ServerCore *core)
    : m_sd(socketDescriptor)
    , m_core(core)
{
}

ClientTask::~ClientTask()
{
}

QString ClientTask::nickname() const
{
    QMutexLocker lock(&m_outMutex);
    return m_nick;
}

void ClientTask::clearNickname()
{
    QMutexLocker lock(&m_outMutex);
    m_nick.clear();
}

void ClientTask::enqueue(const QByteArray &packet)
{
    QMutexLocker lock(&m_outMutex);
    m_outbox.append(packet);
}

void ClientTask::run()
{
    // socket 必须在「将要使用它的线程」里创建 —— 这是 Qt 线程亲和性的硬要求
    m_sock = new QTcpSocket();
    if (!m_sock->setSocketDescriptor(m_sd)) {
        m_core->postLog(QStringLiteral("接管连接失败：%1").arg(m_sock->errorString()));
        delete m_sock;
        m_sock = nullptr;
        m_core->taskFinished(this);
        return;
    }

    while (!m_core->isStopping()) {
        // 1) 等数据（20ms 超时，用于周期性检查停止标志与发送队列）
        m_sock->waitForReadyRead(20);
        if (m_sock->bytesAvailable() > 0) {
            m_buffer.append(m_sock->readAll());
            processBuffer();
        }

        // 2) 把队列里的数据写出去（广播时别的线程会往这里塞包）
        flushOutbox();

        if (m_sock->state() != QAbstractSocket::ConnectedState)
            break;
    }

    // 退出前注销（广播「用户离开」+ 新的在线列表；未登录时内部会直接返回）
    m_core->unregisterUser(this);

    m_sock->disconnectFromHost();
    delete m_sock;
    m_sock = nullptr;
    m_core->taskFinished(this);
}

void ClientTask::processBuffer()
{
    // 按行切分：一行 = 一条 JSON（粘包/半包都靠缓冲区处理）
    for (;;) {
        const int nl = m_buffer.indexOf('\n');
        if (nl < 0)
            break;
        const QByteArray line = m_buffer.left(nl).trimmed();
        m_buffer.remove(0, nl + 1);
        if (!line.isEmpty())
            handleFrame(line);
    }
    if (m_buffer.size() > 1024 * 1024)          // 防止对方不换行把内存撑爆
        m_buffer.clear();
}

void ClientTask::handleFrame(const QByteArray &line)
{
    QJsonObject obj;
    if (!ChatProto::decode(line, &obj)) {
        m_core->postLog(QStringLiteral("收到无法解析的 JSON：%1").arg(QString::fromUtf8(line)));
        enqueue(ChatProto::error(QStringLiteral("消息不是合法的 JSON 对象")));
        return;
    }

    m_core->postJson(line);
    const QString type = ChatProto::typeOf(obj);

    if (type == QStringLiteral("login")) {
        doLogin(obj.value(QStringLiteral("text")).toString().trimmed());
        return;
    }

    const QString nick = nickname();
    if (nick.isEmpty()) {
        enqueue(ChatProto::error(QStringLiteral("请先登录再发送消息")));
        return;
    }

    if (type == QStringLiteral("message")) {
        // 广播：sender 以服务器记录为准，不信任客户端自报的身份
        const QString text = obj.value(QStringLiteral("text")).toString();
        m_core->broadcast(ChatProto::message(nick, text));
        return;
    }

    if (type == QStringLiteral("private")) {
        // 选做：私聊经服务器中转，只发给目标与发件人
        const QString to = obj.value(QStringLiteral("to")).toString();
        const QString text = obj.value(QStringLiteral("text")).toString();
        if (!m_core->sendToUser(to, ChatProto::privateMessage(nick, to, text))) {
            enqueue(ChatProto::error(QStringLiteral("用户「%1」不在线，私聊未送达。").arg(to)));
        } else {
            enqueue(ChatProto::privateMessage(nick, to, text));
        }
        return;
    }

    m_core->postLog(QStringLiteral("未知消息类型：%1").arg(type));
    enqueue(ChatProto::error(QStringLiteral("未知的消息类型：%1").arg(type)));
}

bool ClientTask::doLogin(const QString &name)
{
    if (name.isEmpty()) {
        enqueue(ChatProto::error(QStringLiteral("昵称不能为空")));
        return false;
    }
    if (name.size() > 32) {
        enqueue(ChatProto::error(QStringLiteral("昵称太长（最多 32 个字符）")));
        return false;
    }
    if (!nickname().isEmpty()) {
        enqueue(ChatProto::system(QStringLiteral("你已经登录过了")));
        return true;
    }

    {
        QMutexLocker lock(&m_outMutex);
        m_nick = name;           // 先记昵称，注册和后续广播的日志里才能带上名字
    }

    QString err;
    if (!m_core->registerUser(this, name, &err)) {
        clearNickname();
        enqueue(ChatProto::error(err));
        return false;
    }

    m_core->postLog(QStringLiteral("用户登录：%1").arg(name));
    m_core->broadcast(ChatProto::newUser(name));
    m_core->broadcast(ChatProto::userList(m_core->userList()));
    return true;
}

void ClientTask::flushOutbox()
{
    QList<QByteArray> pending;
    {
        QMutexLocker lock(&m_outMutex);
        if (m_outbox.isEmpty())
            return;
        pending.swap(m_outbox);          // 取走队列，锁只占一小会儿
    }

    for (const QByteArray &p : pending)
        m_sock->write(p);
    m_sock->flush();
}
