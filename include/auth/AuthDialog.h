#pragma once

#include "auth/UserSession.h"
#include <QDialog>

class QLineEdit;
class QLabel;
class QPushButton;
class QCheckBox;
class QComboBox;
class QProgressBar;

class AuthDialog final : public QDialog {
public:
    explicit AuthDialog(QWidget *parent = nullptr);
    UserSession session() const { return session_; }
    static QString makePasswordHash(const QString &password);
    static bool verifyPasswordHash(const QString &password, const QString &encodedHash);
    static QString passwordPolicyError(const QString &password);

private:
    bool inspectAuthTable(bool *firstAdminRequired, QString *error);
    void submit();
    void issueRecoveryCode();
    void resetForgottenPassword();
    QString authenticatedHash_;
    void updateMode(bool firstAdminRequired);
    bool createFirstAdmin(const QString &username, const QString &password, QString *error);
    bool authenticate(const QString &username, const QString &password, QString *error);


    QLineEdit *usernameEdit_ = nullptr;
    QLineEdit *passwordEdit_ = nullptr;
    QLineEdit *confirmEdit_ = nullptr;
    QLabel *messageLabel_ = nullptr;
    QLabel *usernameLabel_ = nullptr;
    QLabel *passwordLabel_ = nullptr;
    QLabel *versionLabel_ = nullptr;
    QPushButton *submitButton_ = nullptr;
    QPushButton *showPasswordButton_ = nullptr;
    QCheckBox *rememberUsernameCheck_ = nullptr;
    QComboBox *languageCombo_ = nullptr;
    QProgressBar *busyIndicator_ = nullptr;
    bool firstAdminRequired_ = false;
    bool passwordVisible_ = false;
    UserSession session_;
};
