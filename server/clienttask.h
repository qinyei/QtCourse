#ifndef CLIENTTASK_H
#define CLIENTTASK_H

#include <QByteArray>
#include <QList>
#include <QMutex>
#include <QRunnable>
#include <QString>

class QTcpSocket;
class ServerCore;

/**
 * 一个客户端连接对应一个 ClientTask（放进 QThreadPool 并发执行）。
 *
 * 线程规则（实验要求的重点）：
 *  - QTcpSocket 在 run() 里创建，因此「对象属于当前工作线程」，读写全部发生在这个线程里，
 *    不与其他线程共享 socket（Qt 的 socket 不是线程安全的）。
 *  - 其他线程要给它发数据，只能调 enqueue()（加锁写入发送队列），由本线程在循环里取出写出去。
 *  - 共享的在线用户表由 ServerCore 的互斥量保护。
 */
class ClientTask : public QRunnable
{
public:
    ClientTask(qintptr socketDescriptor, ServerCore *core);
    ~ClientTask() override;

    void run() override;

    // 线程安全：把一包数据放进该连接的发送队列
    void enqueue(const QByteArray &packet);

    QString nickname() const;
    void    clearNickname();

private:
    void processBuffer();
    void handleFrame(const QByteArray &line);
    void flushOutbox();
    bool doLogin(const QString &name);

    qintptr            m_sd;
    ServerCore        *m_core;
    QTcpSocket        *m_sock = nullptr;
    QByteArray         m_buffer;
    QString            m_nick;
    mutable QMutex     m_outMutex;
    QList<QByteArray>  m_outbox;
};

#endif // CLIENTTASK_H
