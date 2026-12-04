#include "loginpage.h"

#include "appinfo.h"
#include "service/queryservice.h"

#include <QApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

LoginPage::LoginPage(QWidget *parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("loginPage"));

    QVBoxLayout *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);

    // ------- 顶部抬头（沿用实验指导书的「‹ 标题」样式） -------
    QWidget *header = new QWidget(this);
    header->setObjectName(QStringLiteral("pageHeader"));
    QHBoxLayout *hl = new QHBoxLayout(header);
    hl->setContentsMargins(12, 8, 12, 8);
    QLabel *title = new QLabel(QStringLiteral("登录"), header);
    title->setAlignment(Qt::AlignCenter);
    title->setStyleSheet(QStringLiteral("font-size:15px;font-weight:600;"));
    hl->addWidget(title);
    root->addWidget(header);

    // ------- 中央卡片 -------
    QVBoxLayout *center = new QVBoxLayout;
    center->setAlignment(Qt::AlignCenter);
    center->addStretch(1);

    QLabel *welcome = new QLabel(QStringLiteral("欢迎使用诊疗系统"), this);
    welcome->setAlignment(Qt::AlignCenter);
    welcome->setStyleSheet(QStringLiteral("font-size:26px;font-weight:700;color:#1f3a5f;"));
    center->addWidget(welcome);

    QLabel *sub = new QLabel(QStringLiteral("Hospital Information Management · Qt SQL + Model/View"), this);
    sub->setAlignment(Qt::AlignCenter);
    sub->setStyleSheet(QStringLiteral("color:#7a8899;margin-bottom:18px;"));
    center->addWidget(sub);

    m_infoLabel = new QLabel(this);
    m_infoLabel->setAlignment(Qt::AlignCenter);
    m_infoLabel->setStyleSheet(QStringLiteral("color:#1565c0;"));
    m_infoLabel->hide();
    center->addWidget(m_infoLabel);

    QWidget *formBox = new QWidget(this);
    formBox->setFixedWidth(360);
    QVBoxLayout *fl = new QVBoxLayout(formBox);
    fl->setContentsMargins(0, 10, 0, 0);
    fl->setSpacing(10);

    QHBoxLayout *row1 = new QHBoxLayout;
    QLabel *lb1 = new QLabel(QStringLiteral("用户名："), formBox);
    lb1->setFixedWidth(70);
    lb1->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_userEdit = new QLineEdit(formBox);
    m_userEdit->setPlaceholderText(QStringLiteral("admin"));
    m_userEdit->setText(QStringLiteral("admin"));
    row1->addWidget(lb1);
    row1->addWidget(m_userEdit);
    fl->addLayout(row1);

    QHBoxLayout *row2 = new QHBoxLayout;
    QLabel *lb2 = new QLabel(QStringLiteral("密码："), formBox);
    lb2->setFixedWidth(70);
    lb2->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_pwdEdit = new QLineEdit(formBox);
    m_pwdEdit->setEchoMode(QLineEdit::Password);
    m_pwdEdit->setPlaceholderText(QStringLiteral("请输入密码"));
    row2->addWidget(lb2);
    row2->addWidget(m_pwdEdit);
    fl->addLayout(row2);

    m_errorLabel = new QLabel(this);
    m_errorLabel->setAlignment(Qt::AlignCenter);
    m_errorLabel->setStyleSheet(QStringLiteral("color:#c62828;font-weight:600;"));
    m_errorLabel->setWordWrap(true);
    m_errorLabel->hide();
    fl->addWidget(m_errorLabel);

    QHBoxLayout *btns = new QHBoxLayout;
    QPushButton *cancel = new QPushButton(QStringLiteral("退出"), formBox);
    cancel->setMinimumHeight(34);
    m_loginBtn = new QPushButton(QStringLiteral("登 录"), formBox);
    m_loginBtn->setMinimumHeight(34);
    m_loginBtn->setDefault(true);
    m_loginBtn->setStyleSheet(QStringLiteral(
        "QPushButton{background:#1f6feb;color:white;border:none;border-radius:4px;font-weight:600;}"
        "QPushButton:hover{background:#1a5fcc;}"));
    btns->addWidget(cancel);
    btns->addWidget(m_loginBtn);
    fl->addLayout(btns);

    QLabel *demoHint = new QLabel(
        QStringLiteral("演示账号：admin / 123456（管理员）　doctor01 / 123456（医生）"), formBox);
    demoHint->setAlignment(Qt::AlignCenter);
    demoHint->setStyleSheet(QStringLiteral("color:#8a97a6;font-size:11px;margin-top:6px;"));
    fl->addWidget(demoHint);

    center->addWidget(formBox, 0, Qt::AlignHCenter);
    center->addStretch(1);

    QLabel *footer = new QLabel(AppInfo::banner(), this);
    footer->setAlignment(Qt::AlignCenter);
    footer->setStyleSheet(QStringLiteral("color:#8a97a6;padding:6px;"));
    center->addWidget(footer);

    root->addLayout(center);

    connect(m_loginBtn, &QPushButton::clicked, this, &LoginPage::onLoginClicked);
    connect(cancel, &QPushButton::clicked, this, [] { qApp->quit(); });
    connect(m_pwdEdit, &QLineEdit::returnPressed, this, &LoginPage::onLoginClicked);
    connect(m_userEdit, &QLineEdit::returnPressed, this, [this] { m_pwdEdit->setFocus(); });
}

void LoginPage::focusInput()
{
    m_userEdit->setFocus();
    m_userEdit->selectAll();
}

void LoginPage::setInfoText(const QString &text)
{
    m_infoLabel->setText(text);
    m_infoLabel->setVisible(!text.isEmpty());
}

void LoginPage::onLoginClicked()
{
    m_errorLabel->hide();

    // 前端先做空值拦截，避免把空串送去数据库
    if (m_userEdit->text().trimmed().isEmpty() || m_pwdEdit->text().isEmpty()) {
        m_errorLabel->setText(QStringLiteral("用户名和密码都不能为空。"));
        m_errorLabel->show();
        return;
    }

    m_loginBtn->setEnabled(false);
    const QueryService::LoginResult r = QueryService::login(m_userEdit->text(), m_pwdEdit->text());
    m_loginBtn->setEnabled(true);

    if (!r.ok) {
        ++m_failCount;
        m_errorLabel->setText(QStringLiteral("%1（连续失败 %2 次）").arg(r.message).arg(m_failCount));
        m_errorLabel->show();
        m_pwdEdit->clear();
        m_pwdEdit->setFocus();
        return;
    }

    m_failCount = 0;
    const QString loginName = m_userEdit->text().trimmed();
    m_pwdEdit->clear();
    QueryService::logEvent(r.userId, loginName,
                           QStringLiteral("登录系统（角色：%1）").arg(r.role));
    emit loginSucceeded(r.userId, r.fullName, r.role);
}
