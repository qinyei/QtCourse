#include "mainwindow.h"

#include "appinfo.h"
#include "crudpage.h"
#include "db/database.h"
#include "homepage.h"
#include "loginpage.h"
#include "patientpage.h"
#include "service/queryservice.h"

#include <QAction>
#include <QApplication>
#include <QLabel>
#include <QMessageBox>
#include <QShortcut>
#include <QStackedWidget>
#include <QStatusBar>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("医院诊疗系统 —— 用户信息管理（Qt SQL + Model/View）"));
    resize(1180, 720);
    setMinimumSize(980, 620);

    m_stack = new QStackedWidget(this);
    setCentralWidget(m_stack);

    setupPages();
    setupStatusBar();
    startAtLogin();

    // Alt+← 返回首页（与浏览器习惯一致）
    QShortcut *back = new QShortcut(QKeySequence(Qt::ALT | Qt::Key_Left), this);
    connect(back, &QShortcut::activated, this, [this] {
        if (m_stack->currentWidget() != m_login && m_stack->currentWidget() != m_home)
            goHome();
    });
}

void MainWindow::setupPages()
{
    m_login = new LoginPage(m_stack);
    m_home = new HomePage(m_stack);
    m_patient = new PatientPage(m_stack);

    // ---- 医生管理页：Config 描述「表 + 显示 SQL + 表单字段」 ----
    CrudPage::Config doctorCfg;
    doctorCfg.title    = QStringLiteral("医生管理");
    doctorCfg.table    = QStringLiteral("Doctor");
    doctorCfg.idPrefix = QStringLiteral("DC");
    doctorCfg.idWidth  = 2;
    doctorCfg.listSql  = QStringLiteral(
        "SELECT d.ID AS 编号, d.EMPLOYEENO AS 工号, d.NAME AS 姓名, "
        "       CASE d.SEX WHEN 1 THEN '男' ELSE '女' END AS 性别, "
        "       d.TITLE AS 职称, IFNULL(dp.NAME,'未指定') AS 科室, d.PHONE AS 电话 "
        "FROM Doctor d LEFT JOIN Department dp ON d.DEPARTMENT_ID = dp.ID ORDER BY d.ID");
    doctorCfg.searchSql = QStringLiteral(
        "SELECT d.ID AS 编号, d.EMPLOYEENO AS 工号, d.NAME AS 姓名, "
        "       CASE d.SEX WHEN 1 THEN '男' ELSE '女' END AS 性别, "
        "       d.TITLE AS 职称, IFNULL(dp.NAME,'未指定') AS 科室, d.PHONE AS 电话 "
        "FROM Doctor d LEFT JOIN Department dp ON d.DEPARTMENT_ID = dp.ID "
        "WHERE d.NAME LIKE ? OR d.EMPLOYEENO LIKE ? OR d.PHONE LIKE ? OR d.TITLE LIKE ? "
        "ORDER BY d.ID");
    {
        FieldSpec f; f.column = QStringLiteral("ID"); f.label = QStringLiteral("编号");
        f.kind = FieldSpec::ReadOnly; doctorCfg.specs << f;
        FieldSpec g; g.column = QStringLiteral("EMPLOYEENO"); g.label = QStringLiteral("工号");
        g.required = true; g.placeholder = QStringLiteral("如 E1005"); doctorCfg.specs << g;
        FieldSpec h; h.column = QStringLiteral("NAME"); h.label = QStringLiteral("姓名");
        h.required = true; doctorCfg.specs << h;
        FieldSpec s; s.column = QStringLiteral("SEX"); s.label = QStringLiteral("性别");
        s.kind = FieldSpec::Combo;
        s.comboTexts = QStringList() << QStringLiteral("男") << QStringLiteral("女");
        s.comboKeys  = QStringList() << QStringLiteral("1") << QStringLiteral("2");
        s.required = true; doctorCfg.specs << s;
        FieldSpec t; t.column = QStringLiteral("TITLE"); t.label = QStringLiteral("职称");
        t.placeholder = QStringLiteral("如 主治医师"); doctorCfg.specs << t;
        FieldSpec dp; dp.column = QStringLiteral("DEPARTMENT_ID"); dp.label = QStringLiteral("所属科室");
        dp.kind = FieldSpec::Combo;
        dp.comboTexts << QStringLiteral("未指定"); dp.comboKeys << QString();
        const QList<QPair<QString, QString> > depts = QueryService::departments();
        for (const QPair<QString, QString> &d : depts) {
            dp.comboTexts << d.second; dp.comboKeys << d.first;
        }
        doctorCfg.specs << dp;
        FieldSpec p; p.column = QStringLiteral("PHONE"); p.label = QStringLiteral("电话");
        p.maxLength = 20; doctorCfg.specs << p;
    }
    m_doctor = new CrudPage(doctorCfg, m_stack);

    // ---- 科室管理页 ----
    CrudPage::Config deptCfg;
    deptCfg.title    = QStringLiteral("科室管理");
    deptCfg.table    = QStringLiteral("Department");
    deptCfg.idPrefix = QStringLiteral("D");
    deptCfg.idWidth  = 3;
    deptCfg.listSql  = QStringLiteral(
        "SELECT ID AS 编号, NAME AS 科室名称, IFNULL(LOCATION,'—') AS 位置, "
        "       IFNULL(PHONE,'—') AS 联系电话 FROM Department ORDER BY ID");
    deptCfg.searchSql = QStringLiteral(
        "SELECT ID AS 编号, NAME AS 科室名称, IFNULL(LOCATION,'—') AS 位置, "
        "       IFNULL(PHONE,'—') AS 联系电话 FROM Department "
        "WHERE NAME LIKE ? OR LOCATION LIKE ? OR PHONE LIKE ? OR ID LIKE ? ORDER BY ID");
    {
        FieldSpec f; f.column = QStringLiteral("ID"); f.label = QStringLiteral("编号");
        f.kind = FieldSpec::ReadOnly; deptCfg.specs << f;
        FieldSpec n; n.column = QStringLiteral("NAME"); n.label = QStringLiteral("科室名称");
        n.required = true; deptCfg.specs << n;
        FieldSpec l; l.column = QStringLiteral("LOCATION"); l.label = QStringLiteral("位置");
        l.placeholder = QStringLiteral("如 门诊楼2层"); deptCfg.specs << l;
        FieldSpec p; p.column = QStringLiteral("PHONE"); p.label = QStringLiteral("联系电话");
        deptCfg.specs << p;
    }
    m_department = new CrudPage(deptCfg, m_stack);

    // ---- 用户操作记录（只读） ----
    CrudPage::Config historyCfg;
    historyCfg.title     = QStringLiteral("操作记录");
    historyCfg.table     = QStringLiteral("History");
    historyCfg.allowCrud = false;
    historyCfg.listSql = QStringLiteral(
        "SELECT ID AS 序号, IFNULL(USERNAME,'—') AS 用户, EVENT AS 操作内容, "
        "       TIMESTAMP AS 时间 FROM History ORDER BY ID DESC LIMIT 200");
    historyCfg.searchSql = QStringLiteral(
        "SELECT ID AS 序号, IFNULL(USERNAME,'—') AS 用户, EVENT AS 操作内容, "
        "       TIMESTAMP AS 时间 FROM History "
        "WHERE EVENT LIKE ? OR IFNULL(USERNAME,'') LIKE ? OR TIMESTAMP LIKE ? OR CAST(ID AS TEXT) LIKE ? "
        "ORDER BY ID DESC LIMIT 200");
    historyCfg.emptyHint = QStringLiteral("暂无操作记录");
    m_history = new CrudPage(historyCfg, m_stack);

    // ---- 入栈（顺序即页面索引） ----
    m_stack->addWidget(m_login);        // 0
    m_stack->addWidget(m_home);         // 1
    m_stack->addWidget(m_patient);      // 2
    m_stack->addWidget(m_doctor);       // 3
    m_stack->addWidget(m_department);   // 4
    m_stack->addWidget(m_history);      // 5

    // ---- 信号连线：页面不互相引用，全部经由主窗口 ----
    connect(m_login, &LoginPage::loginSucceeded, this, &MainWindow::onLoginSucceeded);
    connect(m_home, &HomePage::patientRequested, this, &MainWindow::goPatient);
    connect(m_home, &HomePage::doctorRequested, this, &MainWindow::goDoctor);
    connect(m_home, &HomePage::departmentRequested, this, &MainWindow::goDepartment);
    connect(m_home, &HomePage::historyRequested, this, &MainWindow::goHistory);
    connect(m_home, &HomePage::logoutRequested, this, &MainWindow::doLogout);

    connect(m_patient, &PatientPage::backRequested, this, &MainWindow::goHome);
    connect(m_patient, &PatientPage::dataChanged, this, &MainWindow::updateStatus);
    connect(m_doctor, &CrudPage::backRequested, this, &MainWindow::goHome);
    connect(m_department, &CrudPage::backRequested, this, &MainWindow::goHome);
    connect(m_history, &CrudPage::backRequested, this, &MainWindow::goHome);
}

void MainWindow::setupStatusBar()
{
    m_devLabel = new QLabel(AppInfo::banner(), this);
    m_devLabel->setStyleSheet(QStringLiteral("color:#1f3a5f;font-weight:600;padding:0 6px;"));
    statusBar()->addWidget(m_devLabel);

    m_userLabel = new QLabel(QStringLiteral("未登录"), this);
    m_userLabel->setStyleSheet(QStringLiteral("padding:0 8px;"));
    statusBar()->addPermanentWidget(m_userLabel);

    m_dbLabel = new QLabel(QStringLiteral("数据库：%1").arg(Database::path()), this);
    m_dbLabel->setStyleSheet(QStringLiteral("color:#7a8899;padding:0 8px;"));
    m_dbLabel->setToolTip(QStringLiteral("SQLite 数据库文件的实际路径"));
    statusBar()->addPermanentWidget(m_dbLabel);

    statusBar()->setStyleSheet(QStringLiteral(
        "QStatusBar{background:#eef2f7;border-top:1px solid #d8dee7;}"));
}

void MainWindow::startAtLogin()
{
    m_userId.clear();
    m_userName.clear();
    m_role.clear();
    m_home->setUserInfo(QString(), QString());
    showPage(m_login);
    m_login->focusInput();
    updateStatus();
}

void MainWindow::showPage(QWidget *page)
{
    if (!page)
        return;
    m_stack->setCurrentWidget(page);

    // 进入页面时重读数据库，保证「切回来看到的是最新数据」
    if (page == m_patient)
        m_patient->activate();
    else if (page == m_doctor || page == m_department || page == m_history)
        static_cast<CrudPage *>(page)->activate();
}

void MainWindow::onLoginSucceeded(const QString &userId, const QString &fullName,
                                  const QString &role)
{
    m_userId   = userId;
    m_userName = fullName;
    m_role     = role;
    m_home->setUserInfo(fullName, role);
    updateStatus();
    showPage(m_home);
}

void MainWindow::goHome()    { showPage(m_home); m_home->setUserInfo(m_userName, m_role); }
void MainWindow::goPatient() { showPage(m_patient); m_patient->focusSearch(); }
void MainWindow::goDoctor()  { showPage(m_doctor); }
void MainWindow::goDepartment() { showPage(m_department); }
void MainWindow::goHistory() { showPage(m_history); }

void MainWindow::doLogout()
{
    if (m_userName.isEmpty())
        return;
    QueryService::logEvent(m_userId, m_userName, QStringLiteral("退出登录"));
    m_login->setInfoText(QStringLiteral("已退出登录，请重新输入凭据。"));
    m_login->focusInput();
    startAtLogin();
}

void MainWindow::updateStatus()
{
    const QString roleText = (m_role == QStringLiteral("admin"))
                                 ? QStringLiteral("系统管理员") : QStringLiteral("医生");
    if (m_userName.isEmpty())
        m_userLabel->setText(QStringLiteral("未登录"));
    else
        m_userLabel->setText(QStringLiteral("当前用户：%1（%2）").arg(m_userName, roleText));

    m_dbLabel->setText(QStringLiteral("数据库：%1　患者 %2 条")
                           .arg(Database::path())
                           .arg(QueryService::patientCount()));
}
