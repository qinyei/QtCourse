#ifndef LOGINPAGE_H
#define LOGINPAGE_H

#include <QWidget>

class QLineEdit;
class QLabel;
class QPushButton;

/**
 * 登录页（QStackedWidget 的第 0 页）。
 * 只负责界面与输入校验，真正的凭据比对交给 QueryService::login()。
 */
class LoginPage : public QWidget
{
    Q_OBJECT
public:
    explicit LoginPage(QWidget *parent = nullptr);

    void focusInput();
    void setInfoText(const QString &text);   // 例如「会话已退出，请重新登录」

signals:
    void loginSucceeded(const QString &userId, const QString &fullName, const QString &role);

private slots:
    void onLoginClicked();

private:
    QLineEdit   *m_userEdit = nullptr;
    QLineEdit   *m_pwdEdit  = nullptr;
    QLabel      *m_errorLabel = nullptr;
    QLabel      *m_infoLabel = nullptr;
    QPushButton *m_loginBtn = nullptr;
    int          m_failCount = 0;
};

#endif // LOGINPAGE_H
