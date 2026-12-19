#include "serverwindow.h"

#include "servercore.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QStringList>
#include <QTimer>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

ServerWindow::ServerWindow(QWidget *parent)
    : QWidget(parent)
{
    setWindowTitle(QStringLiteral("聊天室服务器 —— 廖鑫宇 2024414290321"));
    resize(880, 620);

    QVBoxLayout *root = new QVBoxLayout(this);
    root->setContentsMargins(10, 10, 10, 10);
    root->setSpacing(8);

    // ---- 顶部控制条 ----
    QHBoxLayout *bar = new QHBoxLayout;
    bar->setSpacing(8);

    bar->addWidget(new QLabel(QStringLiteral("监听端口："), this));
    m_portSpin = new QSpinBox(this);
    m_portSpin->setRange(1024, 65535);
    m_portSpin->setValue(12345);
    m_portSpin->setFixedWidth(96);
    bar->addWidget(m_portSpin);

    m_toggleBtn = new QPushButton(QStringLiteral("启动服务器"), this);
    m_toggleBtn->setMinimumWidth(110);
    m_toggleBtn->setStyleSheet(QStringLiteral(
        "QPushButton{background:#1f6feb;color:white;border:none;border-radius:4px;padding:6px 14px;font-weight:600;}"
        "QPushButton:hover{background:#1857c4;}"));
    bar->addWidget(m_toggleBtn);

    m_onlineLabel = new QLabel(QStringLiteral("在线 0 人"), this);
    m_onlineLabel->setStyleSheet(QStringLiteral("color:#43536b;font-weight:600;padding-left:8px;"));
    bar->addWidget(m_onlineLabel);

    bar->addStretch(1);
    QLabel *dev = new QLabel(QStringLiteral("廖鑫宇 · 2024414290321"), this);
    dev->setStyleSheet(QStringLiteral("color:#8a97a6;"));
    bar->addWidget(dev);
    root->addLayout(bar);

    // ---- 日志区 ----
    root->addWidget(new QLabel(QStringLiteral("服务器日志"), this));
    m_logView = new QPlainTextEdit(this);
    m_logView->setReadOnly(true);
    m_logView->setStyleSheet(QStringLiteral(
        "QPlainTextEdit{font-family:Consolas,'Courier New',monospace;font-size:12px;"
        "background:#fbfcfe;border:1px solid #d8dee7;}"));
    root->addWidget(m_logView, 1);

    // ---- 状态 ----
    QLabel *tip = new QLabel(QStringLiteral(
        "提示：点击「停止服务器」会断开所有在线连接；客户端退出或断线时服务器会自动广播离场与新的在线列表。"), this);
    tip->setStyleSheet(QStringLiteral("color:#8a97a6;font-size:12px;"));
    root->addWidget(tip);

    m_core = new ServerCore(this);
    connect(m_core, &ServerCore::logMessage, this, &ServerWindow::onLog);
    connect(m_core, &ServerCore::onlineChanged, this, &ServerWindow::onOnlineChanged);
    connect(m_toggleBtn, &QPushButton::clicked, this, &ServerWindow::onToggleServer);

    // 可选启动参数：--port=12345 --autostart（自动化测试/演示用）
    const QStringList args = QCoreApplication::arguments();
    for (int i = 1; i < args.size(); ++i) {
        if (args.at(i).startsWith(QStringLiteral("--port="))) {
            bool ok = false;
            const int p = args.at(i).mid(7).toInt(&ok);
            if (ok && p >= 1024 && p <= 65535)
                m_portSpin->setValue(p);
        }
    }
    if (args.contains(QStringLiteral("--autostart")))
        QTimer::singleShot(0, this, &ServerWindow::onToggleServer);
}

void ServerWindow::onToggleServer()
{
    if (!m_running) {
        QString err;
        if (!m_core->start(quint16(m_portSpin->value()), &err)) {
            // 启动失败必须给出明确原因（端口被占用等）
            QMessageBox::critical(this, QStringLiteral("服务器启动失败"), err);
            onLog(QStringLiteral("启动失败：%1").arg(err));
            return;
        }
        m_running = true;
        m_toggleBtn->setText(QStringLiteral("停止服务器"));
        m_toggleBtn->setStyleSheet(QStringLiteral(
            "QPushButton{background:#d93025;color:white;border:none;border-radius:4px;padding:6px 14px;font-weight:600;}"
            "QPushButton:hover{background:#b3261e;}"));
        m_portSpin->setEnabled(false);
    } else {
        m_core->stop();
        m_running = false;
        m_toggleBtn->setText(QStringLiteral("启动服务器"));
        m_toggleBtn->setStyleSheet(QStringLiteral(
            "QPushButton{background:#1f6feb;color:white;border:none;border-radius:4px;padding:6px 14px;font-weight:600;}"
            "QPushButton:hover{background:#1857c4;}"));
        m_portSpin->setEnabled(true);
    }
}

void ServerWindow::onLog(const QString &line)
{
    const QString ts = QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss"));
    m_logView->appendPlainText(QStringLiteral("[%1] %2").arg(ts, line));
}

void ServerWindow::onOnlineChanged(int count, const QStringList &users)
{
    if (users.isEmpty())
        m_onlineLabel->setText(QStringLiteral("在线 %1 人").arg(count));
    else
        m_onlineLabel->setText(QStringLiteral("在线 %1 人：%2").arg(count).arg(users.join(QStringLiteral("、"))));
}
