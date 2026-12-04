#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

class QStackedWidget;
class QLabel;
class LoginPage;
class HomePage;
class PatientPage;
class CrudPage;

/**
 * 主窗口：用 QStackedWidget 承载全部页面，负责页面切换与全局状态。
 *
 * 页面只发信号（例如 PatientPage::backRequested），由本窗口决定切到哪一页，
 * 页面之间互不引用 —— 这就是 MVC 里「界面只描述自己，流程由控制器决定」的做法。
 */
class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

    void startAtLogin();

private slots:
    void onLoginSucceeded(const QString &userId, const QString &fullName, const QString &role);
    void goHome();
    void goPatient();
    void goDoctor();
    void goDepartment();
    void goHistory();
    void doLogout();

private:
    void setupPages();
    void setupStatusBar();
    void showPage(QWidget *page);
    void updateStatus();

    QStackedWidget *m_stack = nullptr;
    LoginPage      *m_login = nullptr;
    HomePage       *m_home = nullptr;
    PatientPage    *m_patient = nullptr;
    CrudPage       *m_doctor = nullptr;
    CrudPage       *m_department = nullptr;
    CrudPage       *m_history = nullptr;

    QLabel *m_devLabel = nullptr;
    QLabel *m_userLabel = nullptr;
    QLabel *m_dbLabel = nullptr;

    QString m_userId;
    QString m_userName;
    QString m_role;
};

#endif // MAINWINDOW_H
