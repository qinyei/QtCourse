#include "homepage.h"

#include "appinfo.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

HomePage::HomePage(QWidget *parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("homePage"));

    QVBoxLayout *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);

    QWidget *header = new QWidget(this);
    header->setObjectName(QStringLiteral("pageHeader"));
    QHBoxLayout *hl = new QHBoxLayout(header);
    hl->setContentsMargins(12, 8, 12, 8);
    QLabel *title = new QLabel(QStringLiteral("欢迎"), header);
    title->setAlignment(Qt::AlignCenter);
    title->setStyleSheet(QStringLiteral("font-size:15px;font-weight:600;"));
    hl->addWidget(title);
    root->addWidget(header);

    QVBoxLayout *body = new QVBoxLayout;
    body->setContentsMargins(24, 18, 24, 12);

    m_userLabel = new QLabel(this);
    m_userLabel->setStyleSheet(QStringLiteral("color:#43536b;font-size:14px;"));
    body->addWidget(m_userLabel);
    body->addSpacing(24);

    QHBoxLayout *cards = new QHBoxLayout;
    cards->setSpacing(22);
    cards->addStretch(1);

    QPushButton *patient = makeModuleCard(QStringLiteral("患者管理"),
                                          QStringLiteral("列表 / 查询 / 增删改"),
                                          QStringLiteral("#1f6feb"), QStringLiteral("cardPatient"));
    QPushButton *doctor = makeModuleCard(QStringLiteral("医生管理"),
                                         QStringLiteral("医生档案与所属科室"),
                                         QStringLiteral("#0f9d58"), QStringLiteral("cardDoctor"));
    QPushButton *dept = makeModuleCard(QStringLiteral("科室管理"),
                                       QStringLiteral("科室与联系方式"),
                                       QStringLiteral("#f29900"), QStringLiteral("cardDept"));    cards->addWidget(dept);
    cards->addWidget(doctor);
    cards->addWidget(patient);
    cards->addStretch(1);
    body->addLayout(cards);

    body->addSpacing(18);
    QHBoxLayout *row = new QHBoxLayout;
    row->addStretch(1);
    QPushButton *history = new QPushButton(QStringLiteral("用户操作记录"), this);
    history->setMinimumHeight(32);
    history->setCursor(Qt::PointingHandCursor);
    row->addWidget(history);
    QPushButton *logout = new QPushButton(QStringLiteral("退出登录"), this);
    logout->setMinimumHeight(32);
    logout->setCursor(Qt::PointingHandCursor);
    row->addWidget(logout);
    row->addStretch(1);
    body->addLayout(row);

    body->addStretch(1);
    QLabel *footer = new QLabel(AppInfo::banner(), this);
    footer->setAlignment(Qt::AlignCenter);
    footer->setStyleSheet(QStringLiteral("color:#8a97a6;padding:6px;"));
    body->addWidget(footer);

    root->addLayout(body);

    connect(patient, &QPushButton::clicked, this, &HomePage::patientRequested);
    connect(doctor, &QPushButton::clicked, this, &HomePage::doctorRequested);
    connect(dept, &QPushButton::clicked, this, &HomePage::departmentRequested);
    connect(history, &QPushButton::clicked, this, &HomePage::historyRequested);
    connect(logout, &QPushButton::clicked, this, &HomePage::logoutRequested);
}

QPushButton *HomePage::makeModuleCard(const QString &title, const QString &subtitle,
                                      const QString &accent, const QString &objectName)
{
    // 用 QPushButton 承载卡片：天然可点击、可 focus，键盘也能操作
    QPushButton *card = new QPushButton(this);
    card->setObjectName(objectName);
    card->setCursor(Qt::PointingHandCursor);
    card->setMinimumSize(200, 150);
    card->setStyleSheet(QStringLiteral(
        "QPushButton{background:white;border:1px solid #dfe4ea;border-top:4px solid %1;"
        "border-radius:8px;text-align:center;padding:10px;}"
        "QPushButton:hover{background:#f6f9ff;border-color:%1;}"
        "QPushButton:pressed{background:#eaf1ff;}")
        .arg(accent));

    QVBoxLayout *v = new QVBoxLayout(card);
    v->setContentsMargins(14, 18, 14, 14);
    QLabel *t = new QLabel(title, card);
    t->setAlignment(Qt::AlignCenter);
    t->setStyleSheet(QStringLiteral("font-size:19px;font-weight:700;color:#1f2d3d;border:none;background:transparent;"));
    QLabel *s = new QLabel(subtitle, card);
    s->setAlignment(Qt::AlignCenter);
    s->setWordWrap(true);
    s->setStyleSheet(QStringLiteral("color:#7a8899;font-size:12px;border:none;background:transparent;"));
    v->addStretch(1);
    v->addWidget(t);
    v->addWidget(s);
    v->addStretch(1);

    // 卡片内部的 QLabel 不吞点击事件
    t->setAttribute(Qt::WA_TransparentForMouseEvents);
    s->setAttribute(Qt::WA_TransparentForMouseEvents);
    return card;
}

void HomePage::setUserInfo(const QString &fullName, const QString &role)
{
    const QString roleText = (role == QStringLiteral("admin"))
                                 ? QStringLiteral("系统管理员") : QStringLiteral("医生");
    // 管理员账号的显示名本身就叫「系统管理员」，此时不要叠成「系统管理员（系统管理员）」
    if (fullName == roleText || fullName.isEmpty())
        m_userLabel->setText(QStringLiteral("当前登录：%1").arg(roleText));
    else
        m_userLabel->setText(QStringLiteral("当前登录：%1（%2）").arg(fullName, roleText));
}
