#ifndef SERVERCORE_H
#define SERVERCORE_H

#include <QAtomicInt>
#include <QHash>
#include <QMutex>
#include <QObject>
#include <QSet>
#include <QStringList>
#include <QTcpServer>
#include <QThreadPool>

class ClientTask;

/**
 * 服务器核心：QTcpServer + 线程池 + 线程安全的在线用户表。
 *
 * 线程模型：
 *  - 主线程：QTcpServer 受理新连接，把 socketDescriptor 交给 ClientTask；
 *  - 工作线程（QThreadPool）：每个连接的读写 + JSON 解析 + 广播分发都在各自线程；
 *  - 跨线程：只通过「互斥量保护的共享表」和「带锁的发送队列」通信，不直接碰别人的 socket。
 */
class ServerCore : public QObject
{
    Q_OBJECT
public:
    explicit ServerCore(QObject *parent = nullptr);
    ~ServerCore() override;

    bool start(quint16 port, QString *err = nullptr);
    // 由 QTcpServer 子类在「收到新连接」时调用（主线程）：裸描述符交给线程池
    void acceptDescriptor(qintptr socketDescriptor);
    void stop();
    bool isListening() const;
    bool isStopping() const { return m_stopping.loadAcquire() != 0; }

    // ---- 以下方法线程安全，可被任意工作线程调用 ----
    bool registerUser(ClientTask *task, const QString &nickname, QString *err);
    void unregisterUser(ClientTask *task);
    void taskFinished(ClientTask *task);
    void broadcast(const QByteArray &packet, ClientTask *exclude = nullptr);
    bool sendToUser(const QString &nickname, const QByteArray &packet);
    QStringList userList() const;
    int  clientCount() const;
    void postLog(const QString &line);
    void postJson(const QByteArray &packet);   // 把收到的 JSON 原样打到日志

signals:
    void logMessage(const QString &line);
    void onlineChanged(int count, const QStringList &users);

private:
    QTcpServer        *m_server = nullptr;
    QThreadPool        m_pool;
    mutable QMutex     m_mutex;
    QHash<QString, ClientTask *> m_users;    // 昵称 -> 任务
    QSet<ClientTask *> m_tasks;              // 全部存活任务（停止时要等它们退出）
    QAtomicInt         m_stopping;
    quint16            m_port = 0;
};

#endif // SERVERCORE_H
