#ifndef HOMEPAGE_H
#define HOMEPAGE_H

#include <QWidget>

class QLabel;
class QPushButton;

/**
 * 欢迎页（QStackedWidget 的第 1 页）：三个功能模块入口 + 操作记录。
 * 只发信号，不直接操作页面切换 —— 切换由 MainWindow 统一负责。
 */
class HomePage : public QWidget
{
    Q_OBJECT
public:
    explicit HomePage(QWidget *parent = nullptr);

    void setUserInfo(const QString &fullName, const QString &role);

signals:
    void departmentRequested();
    void doctorRequested();
    void patientRequested();
    void historyRequested();
    void logoutRequested();

private:
    QPushButton *makeModuleCard(const QString &title, const QString &subtitle,
                                const QString &accent, const QString &objectName);
    QLabel  *m_userLabel = nullptr;
};

#endif // HOMEPAGE_H
