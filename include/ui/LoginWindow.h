#pragma once

#include <QMainWindow>
#include <memory>

class QLineEdit;
class QPushButton;
class QLabel;
class DatabaseManager;
class AuthenticationService;

class LoginWindow final : public QMainWindow
{
    Q_OBJECT
public:
    explicit LoginWindow(DatabaseManager &db, QWidget *parent = nullptr);
    ~LoginWindow() override;

signals:
    void loginSucceeded();

private:
    void attemptLogin();

    DatabaseManager &db_;
    std::unique_ptr<AuthenticationService> authService_;
    QLineEdit *usernameEdit_ = nullptr;
    QLineEdit *passwordEdit_ = nullptr;
    QPushButton *loginButton_ = nullptr;
    QLabel *errorLabel_ = nullptr;
};
