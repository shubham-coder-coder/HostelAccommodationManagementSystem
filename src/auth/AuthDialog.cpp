#include "auth/AuthDialog.h"
#include "database/DatabaseConfig.h"
#include "database/DatabaseManager.h"
#include "common/PasswordHasher.h"
#include "common/Session.h"
#include "common/Types.h"

#include <QDateTime>
#include <QRegularExpression>
#include <QStringList>
#include <QHBoxLayout>
#include <QFrame>
#include <QFont>
#include <QFormLayout>
#include <QDialogButtonBox>
#include <QStyle>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>
#include <QCheckBox>
#include <QComboBox>
#include <QProgressBar>
#include <QSettings>
#include <QApplication>
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QRandomGenerator>
#include <QEventLoop>
#include <QByteArray>
#include <memory>
#include <stdexcept>

namespace {
QString safeSqlError(const sql::SQLException &e) {
    // Connector messages can contain connection details; show only the generic code.
    return QString("Database operation failed (MySQL error %1, SQL state %2).")
        .arg(e.getErrorCode()).arg(QString::fromStdString(e.getSQLState()));
}
void setMessageErrorStyle(QLabel *label, bool isError) {
    if (!label) return;
    label->setProperty("severity", isError ? "error" : "info");
    label->style()->unpolish(label);
    label->style()->polish(label);
    label->update();
}
} // namespace

AuthDialog::AuthDialog(QWidget *parent) : QDialog(parent) {
    setWindowTitle("HOSTEL ACCOMADATION MANAGEMENT SYSTEM");
    setModal(true);
    setMinimumSize(520, 640);
    resize(580, 680);
    setStyleSheet(R"(
        QDialog {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:1,
                stop:0 #0a0f1d, stop:0.45 #0f172a, stop:1 #0b1120);
            color: #f1f5f9;
            font-family: "Segoe UI", -apple-system, BlinkMacSystemFont, "Inter", "Arial", sans-serif;
        }
        QFrame#loginCard {
            background: #111827;
            border: 1px solid rgba(255, 255, 255, 0.1);
            border-radius: 16px;
        }
        QLabel {
            background: transparent;
            color: #cbd5e1;
        }
        QLabel#brandLogo {
            color: #ffffff;
            font-size: 17pt;
            font-weight: 800;
            letter-spacing: 0.5px;
        }
        QLabel#loginSubtitle {
            color: #94a3b8;
            font-size: 9.5pt;
        }
        QLabel#formLabel {
            color: #94a3b8;
            font-size: 9pt;
            font-weight: 600;
        }
        QLineEdit {
            background: #0b1120;
            color: #f8fafc;
            border: 1px solid #1e293b;
            border-radius: 10px;
            padding: 10px 14px;
            min-height: 20px;
            font-size: 10pt;
            selection-background-color: #2563eb;
        }
        QLineEdit:focus {
            border: 1px solid #3b82f6;
            background: #0c1426;
        }
        QLineEdit:disabled {
            background: #090e18;
            color: #475569;
            border-color: #1e293b;
        }
        QLabel#messageBanner {
            background: rgba(30, 41, 59, 0.6);
            border: 1px solid #334155;
            border-radius: 10px;
            padding: 10px 14px;
            color: #94a3b8;
            font-size: 9pt;
        }
        QLabel#messageBanner[severity="error"] {
            background: rgba(127, 29, 29, 0.28);
            border-color: #7f1d1d;
            color: #fecaca;
        }
        QPushButton {
            background: rgba(255, 255, 255, 0.05);
            color: #cbd5e1;
            border: 1px solid rgba(255, 255, 255, 0.12);
            border-radius: 10px;
            padding: 10px 20px;
            font-weight: 600;
            font-size: 9.5pt;
            min-height: 20px;
        }
        QPushButton:hover {
            background: rgba(255, 255, 255, 0.1);
            color: #ffffff;
            border-color: rgba(255, 255, 255, 0.2);
        }
        QPushButton:focus, QCheckBox:focus, QComboBox:focus {
            outline: none;
            border: 2px solid #60a5fa;
        }
        QComboBox {
            background: #0b1120; color: #f8fafc; border: 1px solid #1e293b;
            border-radius: 8px; padding: 6px 10px; min-height: 20px;
        }
        QCheckBox { color: #cbd5e1; spacing: 8px; }
        QCheckBox::indicator { width: 16px; height: 16px; }
        QPushButton#primaryBtn {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
                stop:0 #2563eb, stop:1 #3b82f6);
            color: #ffffff;
            border: 1px solid #3b82f6;
            font-weight: 700;
            min-width: 120px;
        }
        QPushButton#primaryBtn:hover {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
                stop:0 #1d4ed8, stop:1 #2563eb);
            border-color: #60a5fa;
        }
        QPushButton#primaryBtn:disabled {
            background: #1e293b;
            color: #475569;
            border-color: #1e293b;
        }
        QPushButton[linkButton="true"] {
            background: transparent; border: none; padding: 2px 4px;
            color: #93c5fd; text-decoration: underline; min-height: 18px;
        }
        QPushButton[linkButton="true"]:hover { color: #bfdbfe; }
        QProgressBar#loginBusy {
            border: 0; border-radius: 2px; background: #1e293b; max-height: 4px;
        }
        QProgressBar#loginBusy::chunk { background: #3b82f6; border-radius: 2px; }
    )");

    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(32, 32, 32, 32);
    outer->addStretch(1);

    auto *card = new QFrame(this);
    card->setObjectName("loginCard");
    card->setMaximumWidth(440);
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(32, 28, 32, 28);
    layout->setSpacing(14);

    // Modern brand header with logo badge
    auto *brandRow = new QHBoxLayout;
    brandRow->setSpacing(10);
    auto *logoIcon = new QLabel("<span style='background:#2563eb; color:#ffffff; padding:6px 10px; border-radius:8px; font-size:13pt; font-weight:800;'>🏢</span>", card);
    logoIcon->setTextFormat(Qt::RichText);
    auto *titleBox = new QVBoxLayout;
    titleBox->setSpacing(2);
    auto *title = new QLabel("HOSTEL ACCOMADATION MANAGEMENT SYSTEM", card);
    title->setWordWrap(true);
    title->setObjectName("brandLogo");
    title->setTextFormat(Qt::RichText);
    titleBox->addWidget(title);
    brandRow->addWidget(logoIcon);
    brandRow->addLayout(titleBox, 1);
    layout->addLayout(brandRow);

    auto *divider = new QFrame(card);
    divider->setStyleSheet("background-color: #1e293b; max-height: 1px;");
    layout->addWidget(divider);

    auto *form = new QFormLayout;
    form->setSpacing(12);
    form->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    usernameEdit_ = new QLineEdit(card);
    usernameEdit_->setMaxLength(80);
    usernameEdit_->setPlaceholderText("Enter username");
    usernameEdit_->setAccessibleName("Username");
    passwordEdit_ = new QLineEdit(card);
    passwordEdit_->setEchoMode(QLineEdit::Password);
    passwordEdit_->setPlaceholderText("Enter password");
    passwordEdit_->setAccessibleName("Password");
    confirmEdit_ = new QLineEdit(card);
    confirmEdit_->setEchoMode(QLineEdit::Password);
    confirmEdit_->setPlaceholderText("Confirm your password");
    auto *passwordRow = new QWidget(card);
    auto *passwordRowLayout = new QHBoxLayout(passwordRow);
    passwordRowLayout->setContentsMargins(0, 0, 0, 0);
    passwordRowLayout->setSpacing(6);
    passwordRowLayout->addWidget(passwordEdit_, 1);
    showPasswordButton_ = new QPushButton("Show", passwordRow);
    showPasswordButton_->setAccessibleName("Show password");
    showPasswordButton_->setToolTip("Show or hide the password");
    showPasswordButton_->setMaximumWidth(76);
    passwordRowLayout->addWidget(showPasswordButton_);

    usernameLabel_ = new QLabel("Username", card); usernameLabel_->setObjectName("formLabel");
    passwordLabel_ = new QLabel("Password", card); passwordLabel_->setObjectName("formLabel");
    auto *confLabel = new QLabel("Confirm Password", card); confLabel->setObjectName("formLabel");
    confLabel->setObjectName("confirmPasswordLabel");

    form->addRow(usernameLabel_, usernameEdit_);
    form->addRow(passwordLabel_, passwordRow);
    form->addRow(confLabel, confirmEdit_);
    layout->addLayout(form);

    auto *loginOptions = new QHBoxLayout;
    rememberUsernameCheck_ = new QCheckBox("Remember username", card);
    rememberUsernameCheck_->setToolTip("Remembers only the username on this Windows account; the password is never saved.");
    loginOptions->addWidget(rememberUsernameCheck_);
    loginOptions->addStretch();
    auto *forgotButton = new QPushButton("Forgot password?", card);
    forgotButton->setObjectName("forgotPasswordButton");
    forgotButton->setProperty("linkButton", true);
    loginOptions->addWidget(forgotButton);
    layout->addLayout(loginOptions);

    messageLabel_ = new QLabel(card);
    messageLabel_->setObjectName("messageBanner");
    messageLabel_->setWordWrap(true);
    layout->addWidget(messageLabel_);

    auto *buttons = new QHBoxLayout;
    submitButton_ = new QPushButton("Sign in", card);
    submitButton_->setObjectName("primaryBtn");
    submitButton_->setCursor(Qt::PointingHandCursor);
    auto *cancelButton = new QPushButton("Exit", card);
    cancelButton->setObjectName("exitButton");
    cancelButton->setCursor(Qt::PointingHandCursor);
    buttons->addWidget(cancelButton);
    buttons->addStretch();
    buttons->addWidget(submitButton_);
    layout->addLayout(buttons);

    busyIndicator_ = new QProgressBar(card);
    busyIndicator_->setObjectName("loginBusy");
    busyIndicator_->setRange(0, 0);
    busyIndicator_->setTextVisible(false);
    busyIndicator_->setAccessibleName("Signing in");
    busyIndicator_->hide();
    layout->addWidget(busyIndicator_);

    auto *secNote = new QLabel("🔒  Secured with PBKDF2 SHA-256 Authentication", card);
    secNote->setAlignment(Qt::AlignCenter);
    secNote->setStyleSheet("color: #64748b; font-size: 8pt; margin-top: 6px;");
    layout->addWidget(secNote);

    auto *helpRow = new QHBoxLayout;
    auto *helpButton = new QPushButton("Need help?", card);
    helpButton->setObjectName("helpButton");
    helpButton->setProperty("linkButton", true);
    languageCombo_ = new QComboBox(card);
    languageCombo_->addItem("English");
    languageCombo_->setAccessibleName("Language");
    helpRow->addWidget(helpButton);
    helpRow->addStretch();
    auto *languageLabel = new QLabel("Language", card);
    languageLabel->setObjectName("languageLabel");
    languageLabel->setStyleSheet("color:#94a3b8; font-size:9pt; font-weight:600;");
    helpRow->addWidget(languageLabel);
    helpRow->addWidget(languageCombo_);
    layout->addLayout(helpRow);

    versionLabel_ = new QLabel(card);
    versionLabel_->setAlignment(Qt::AlignCenter);
    versionLabel_->setStyleSheet("color: #64748b; font-size: 8pt;");
    layout->addWidget(versionLabel_);

    auto *centerRow = new QHBoxLayout;
    centerRow->addStretch(1);
    centerRow->addWidget(card);
    centerRow->addStretch(1);
    outer->addLayout(centerRow);
    outer->addStretch(1);

    connect(submitButton_, &QPushButton::clicked, this, [this] { submit(); });
    connect(passwordEdit_, &QLineEdit::returnPressed, this, [this] { submit(); });
    connect(cancelButton, &QPushButton::clicked, this, &QDialog::reject);
    connect(showPasswordButton_, &QPushButton::clicked, this, [this] {
        passwordVisible_ = !passwordVisible_;
        passwordEdit_->setEchoMode(passwordVisible_ ? QLineEdit::Normal : QLineEdit::Password);
        showPasswordButton_->setText(passwordVisible_ ? QStringLiteral("Hide") : QStringLiteral("Show"));
        showPasswordButton_->setAccessibleName(passwordVisible_ ? QStringLiteral("Hide password") : QStringLiteral("Show password"));
    });
    connect(forgotButton, &QPushButton::clicked, this, &AuthDialog::resetForgottenPassword);
    connect(helpButton, &QPushButton::clicked, this, [this] {
        QMessageBox::information(this, QStringLiteral("Sign-in help"),
            QStringLiteral("Contact your hostel administrator if your account is inactive, locked, or not linked to your student record. Administrators can use Manage users to activate accounts, reset passwords, and unlock accounts."));
    });
    connect(rememberUsernameCheck_, &QCheckBox::toggled, this, [this](bool remember) {
        QSettings settings;
        settings.setValue("login/rememberUsername", remember);
        if (remember) {
            if (!usernameEdit_->text().trimmed().isEmpty()) settings.setValue("login/username", usernameEdit_->text().trimmed());
        } else {
            settings.remove("login/username");
        }
    });
    connect(usernameEdit_, &QLineEdit::textChanged, this, [this](const QString &username) {
        if (rememberUsernameCheck_->isChecked() && !username.trimmed().isEmpty())
            QSettings().setValue("login/username", username.trimmed());
    });

    QSettings settings;
    const bool remember = settings.value("login/rememberUsername", false).toBool();
    rememberUsernameCheck_->setChecked(remember);
    if (remember) usernameEdit_->setText(settings.value("login/username").toString());
    versionLabel_->setText(QString("Version %1 • Build %2")
        .arg(QCoreApplication::applicationVersion().isEmpty() ? QStringLiteral("0.1.0") : QCoreApplication::applicationVersion())
        .arg(QString::fromLatin1(__DATE__ " " __TIME__)));

    bool firstAdmin = false;
    QString error;
    if (!inspectAuthTable(&firstAdmin, &error)) {
        messageLabel_->setText(error);
        setMessageErrorStyle(messageLabel_, true);
        submitButton_->setEnabled(false);
        usernameEdit_->setEnabled(false); passwordEdit_->setEnabled(false); confirmEdit_->setEnabled(false);
    } else {
        updateMode(firstAdmin);
        if (firstAdmin) usernameEdit_->setFocus();
        else if (!usernameEdit_->text().isEmpty()) passwordEdit_->setFocus();
        else usernameEdit_->setFocus();
    }
}

bool AuthDialog::inspectAuthTable(bool *firstAdminRequired, QString *error) {
    try {
        auto cfg = DatabaseConfig::load();
        DatabaseManager db(cfg);
        QString connectionError;
        if (!db.connect(&connectionError)) {
            if (error) *error = "Cannot connect to the application database. Check the local config/database.ini and MySQL service, then restart.";
            return false;
        }
        std::unique_ptr<sql::PreparedStatement> stmt(db.connection().prepareStatement(
            "SELECT COUNT(*) FROM information_schema.tables WHERE table_schema = DATABASE() AND table_name = 'app_users'"));
        std::unique_ptr<sql::ResultSet> result(stmt->executeQuery());
        if (!result->next() || result->getUInt64(1) == 0) {
            if (error) *error = "Authentication table is missing. Run database/app_users_auth_foundation_additive.sql against your hostel database, then restart.";
            return false;
        }
        std::unique_ptr<sql::PreparedStatement> count(db.connection().prepareStatement("SELECT COUNT(*) FROM app_users"));
        std::unique_ptr<sql::ResultSet> users(count->executeQuery());
        if (!users->next()) {
            if (error) *error = "Unable to inspect application accounts.";
            return false;
        }
        if (firstAdminRequired) *firstAdminRequired = (users->getUInt64(1) == 0);
        if (error) error->clear();
        return true;
    } catch (const sql::SQLException &e) {
        if (error) *error = safeSqlError(e) + " Confirm the app_users table and database permissions.";
        return false;
    } catch (...) {
        if (error) *error = "Unable to initialize authentication.";
        return false;
    }
}

void AuthDialog::updateMode(bool firstAdminRequired) {
    firstAdminRequired_ = firstAdminRequired;
    confirmEdit_->setVisible(firstAdminRequired_);
    submitButton_->setText(firstAdminRequired_
        ? QStringLiteral("Create administrator")
        : QStringLiteral("Sign in"));
    messageLabel_->setText(firstAdminRequired_
        ? QStringLiteral("First-time setup: create the initial ADMIN account. Use a unique username and a strong password. No default account is supplied.")
        : QStringLiteral("Only active application accounts can sign in. Ask your hostel administrator to request access or resolve an account problem."));
    setMessageErrorStyle(messageLabel_, false);
    confirmEdit_->setEnabled(firstAdminRequired_);
    confirmEdit_->setVisible(firstAdminRequired_);
    // Hide the confirmation row cleanly when normal sign-in is active.
    if (auto *formLayout = confirmEdit_->parentWidget() ? confirmEdit_->parentWidget()->findChild<QFormLayout *>() : nullptr) {
        if (QWidget *label = formLayout->labelForField(confirmEdit_)) label->setVisible(firstAdminRequired_);
    }
    if (rememberUsernameCheck_) rememberUsernameCheck_->setVisible(!firstAdminRequired_);
    if (showPasswordButton_) showPasswordButton_->setVisible(!firstAdminRequired_);
    if (auto *forgot = findChild<QPushButton *>("forgotPasswordButton")) forgot->setVisible(!firstAdminRequired_);
}

QString AuthDialog::makePasswordHash(const QString &password) {
    return PasswordHasher::hash(password);
}

QString AuthDialog::passwordPolicyError(const QString &password) {
    if (password.size() < 12)
        return "Use at least 12 characters.";
    if (password.trimmed() != password)
        return "Do not use leading or trailing spaces.";
    if (!password.contains(QRegularExpression(QStringLiteral("[A-Za-z]"))))
        return "Include at least one English letter.";
    if (!password.contains(QRegularExpression(QStringLiteral("[0-9]"))))
        return "Include at least one number.";
    const QString normalized = password.toLower();
    static const QStringList common = {
        QStringLiteral("password123"), QStringLiteral("password1234"),
        QStringLiteral("admin123456"), QStringLiteral("qwerty123456"),
        QStringLiteral("letmein123456"), QStringLiteral("welcome12345")
    };
    if (common.contains(normalized))
        return "This password is too common. Choose a less predictable one.";
    bool sameCharacter = true;
    for (qsizetype i = 1; i < password.size(); ++i) {
        if (password.at(i) != password.at(0)) { sameCharacter = false; break; }
    }
    if (sameCharacter)
        return "Do not use a password made from one repeated character.";
    return QString();
}

bool AuthDialog::verifyPasswordHash(const QString &password, const QString &encodedHash) {
    return PasswordHasher::verify(password, encodedHash);
}

bool AuthDialog::createFirstAdmin(const QString &username, const QString &password, QString *error) {
    const QString hash = makePasswordHash(password);
    if (hash.isEmpty()) {
        if (error) *error = "Password hashing failed. No account was created.";
        return false;
    }
    try {
        DatabaseManager db(DatabaseConfig::load());
        QString connectionError;
        if (!db.connect(&connectionError)) {
            if (error) *error = "Cannot connect to the application database.";
            return false;
        }
        sql::Connection &conn = db.connection();
        conn.setAutoCommit(false);
        try {
            std::unique_ptr<sql::PreparedStatement> check(conn.prepareStatement("SELECT COUNT(*) FROM app_users FOR UPDATE"));
            std::unique_ptr<sql::ResultSet> result(check->executeQuery());
            if (!result->next() || result->getUInt64(1) != 0) {
                conn.rollback(); conn.setAutoCommit(true);
                if (error) *error = "An application account already exists. Restart and sign in.";
                return false;
            }
            std::unique_ptr<sql::PreparedStatement> insert(conn.prepareStatement(
                "INSERT INTO app_users (username, password_hash, role, is_active, password_changed_at) VALUES (?, ?, 'ADMIN', TRUE, NOW())"));
            insert->setString(1, username.toUtf8().toStdString());
            insert->setString(2, hash.toUtf8().toStdString());
            insert->executeUpdate();
            conn.commit();
            conn.setAutoCommit(true);
            if (error) error->clear();
            return true;
        } catch (...) { conn.rollback(); conn.setAutoCommit(true); throw; }
    } catch (const sql::SQLException &e) {
        if (error) *error = safeSqlError(e);
        return false;
    } catch (...) {
        if (error) *error = "Administrator account creation failed.";
        return false;
    }
}

bool AuthDialog::authenticate(const QString &username, const QString &password, QString *error) {
    try {
        DatabaseManager db(DatabaseConfig::load());
        QString connectionError;
        if (!db.connect(&connectionError)) {
            if (error) *error = "Cannot connect to the application database.";
            return false;
        }
        sql::Connection &conn = db.connection();
        // Login auditing is best-effort: a missing audit migration must not prevent sign-in.
        auto logAttempt = [&](const QString &attemptedUsername, bool success, const QString &reason) {
            try {
                std::unique_ptr<sql::PreparedStatement> audit(conn.prepareStatement(
                    "INSERT INTO app_login_audit (attempted_username, succeeded, failure_reason, attempted_at) VALUES (?, ?, ?, NOW())"));
                audit->setString(1, attemptedUsername.toUtf8().toStdString());
                audit->setBoolean(2, success);
                if (reason.isEmpty()) audit->setNull(3, sql::DataType::VARCHAR);
                else audit->setString(3, reason.toUtf8().toStdString());
                audit->executeUpdate();
            } catch (...) { /* Audit logging must not block authentication. */ }
        };
        std::unique_ptr<sql::PreparedStatement> stmt(conn.prepareStatement(
            "SELECT user_id, password_hash, role, is_active, failed_login_count, locked_until "
            "FROM app_users WHERE username = ? LIMIT 1"));
        stmt->setString(1, username.toUtf8().toStdString());
        std::unique_ptr<sql::ResultSet> result(stmt->executeQuery());
        if (!result->next()) {
            logAttempt(username, false, "UNKNOWN_USERNAME");
            if (error) *error = "Invalid username or password.";
            return false;
        }
        const quint64 userId = result->getUInt64("user_id");
        const QString encoded = QString::fromStdString(result->getString("password_hash"));
        const QString role = QString::fromStdString(result->getString("role"));
        const bool active = result->getBoolean("is_active");
        const QString lockedUntil = result->isNull("locked_until") ? QString() : QString::fromStdString(result->getString("locked_until"));
        if (!active) {
            logAttempt(username, false, "ACCOUNT_INACTIVE");
            if (error) *error = "This account cannot sign in right now. Contact an administrator.";
            return false;
        }
        const QDateTime lockTime = QDateTime::fromString(lockedUntil, "yyyy-MM-dd HH:mm:ss");
        if (lockTime.isValid() && lockTime > QDateTime::currentDateTime()) {
            logAttempt(username, false, "ACCOUNT_LOCKED");
            const qint64 secondsLeft = QDateTime::currentDateTime().secsTo(lockTime);
            const qint64 minutesLeft = qMax<qint64>(1, (secondsLeft + 59) / 60);
            if (error) *error = QString("This account is temporarily locked after repeated failed attempts. Try again in about %1 minute(s), or ask an administrator to unlock it.").arg(minutesLeft);
            return false;
        }
        auto recordFailure = [&](const QString &reason) {
            std::unique_ptr<sql::PreparedStatement> fail(conn.prepareStatement(
                "UPDATE app_users SET failed_login_count = failed_login_count + 1, "
                "locked_until = CASE WHEN failed_login_count + 1 >= 5 THEN DATE_ADD(NOW(), INTERVAL 15 MINUTE) ELSE locked_until END "
                "WHERE user_id = ?"));
            fail->setUInt64(1, userId);
            fail->executeUpdate();
            logAttempt(username, false, reason);
        };
        if (!verifyPasswordHash(password, encoded)) {
            recordFailure("INVALID_PASSWORD");
            if (error) *error = "Invalid username or password. Five failed attempts lock the account for 15 minutes.";
            return false;
        }
        std::unique_ptr<sql::PreparedStatement> reset(conn.prepareStatement(
            "UPDATE app_users SET failed_login_count = 0, locked_until = NULL WHERE user_id = ?"));
        reset->setUInt64(1, userId); reset->executeUpdate();

        quint64 studentId = 0;
        try {
            // A student must be linked by the explicit foreign-key relationship.
            // Never fall back to matching a username against another student's USN.
            std::unique_ptr<sql::PreparedStatement> studStmt(conn.prepareStatement(
                "SELECT student_id FROM active_students WHERE app_user_id = ? LIMIT 1"));
            studStmt->setUInt64(1, userId);
            std::unique_ptr<sql::ResultSet> studRs(studStmt->executeQuery());
            if (studRs->next()) studentId = studRs->getUInt64(1);
        } catch (...) { /* Student linkage is mandatory for student-role access. */ }

        if (role.compare("STUDENT", Qt::CaseInsensitive) == 0 && studentId == 0) {
            logAttempt(username, false, "STUDENT_NOT_LINKED");
            if (error) *error = "This student account is not linked to a student record. Contact an administrator.";
            return false;
        }

        authenticatedHash_ = encoded;
        session_.userId = userId;
        session_.username = username;
        session_.role = role;
        session_.studentId = studentId;

        User u;
        u.setId(static_cast<qint64>(userId));
        u.setUsername(username);
        u.setStudentId(static_cast<qint64>(studentId));
        if (role.compare("ADMIN", Qt::CaseInsensitive) == 0) {
            u.setRole(UserRole::Admin);
        } else if (role.compare("WARDEN", Qt::CaseInsensitive) == 0 ||
                   role.compare("STAFF", Qt::CaseInsensitive) == 0 ||
                   role.compare("TEACHER", Qt::CaseInsensitive) == 0) {
            u.setRole(UserRole::Warden);
        } else {
            u.setRole(UserRole::Student);
        }
        Session::instance().setUser(u);

        logAttempt(username, true, QString());
        if (error) error->clear();
        return true;
    } catch (const sql::SQLException &e) {
        if (error) *error = safeSqlError(e);
        return false;
    } catch (...) {
        if (error) *error = "Sign-in failed.";
        return false;
    }
}

void AuthDialog::issueRecoveryCode() {
    try {
        DatabaseManager db(DatabaseConfig::load());
        QString error;
        if (!db.connect(&error)) throw std::runtime_error("database unavailable");
        QByteArray randomBytes(20, '\0');
        for (char &byte : randomBytes) byte = static_cast<char>(QRandomGenerator::system()->generate() & 0xff);
        const QString code = QString::fromLatin1(randomBytes.toHex());
        const auto digest = QCryptographicHash::hash(code.toLatin1(), QCryptographicHash::Sha256).toHex();
        std::unique_ptr<sql::PreparedStatement> save(db.connection().prepareStatement(
            "UPDATE app_users SET recovery_hash=? WHERE user_id=? AND is_active=TRUE AND recovery_hash IS NULL AND password_hash=?"));
        save->setString(1, digest.toStdString());
        save->setUInt64(2, session_.userId);
        save->setString(3, authenticatedHash_.toStdString());
        if (save->executeUpdate() == 1) {
            QMessageBox box(QMessageBox::Information, "Save your one-time recovery code",
                "Keep this code somewhere private. Use it with your username under Forgot password. "
                "You will receive a new code after resetting your password.\n\n" + code, QMessageBox::Ok, this);
            box.setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
            box.exec();
        }
    } catch (const std::exception &) {
        QMessageBox::warning(this, "Recovery code unavailable",
            "Sign-in succeeded. Ask the administrator to check the database connection and apply the project review migration.");
    }
}

void AuthDialog::resetForgottenPassword() {
    QDialog dialog(this);
    dialog.setWindowTitle(QStringLiteral("Reset forgotten password"));
    QFormLayout form(&dialog);
    QLabel help("Enter the one-time code saved at sign-in. If you have no code, contact the hostel administrator.");
    help.setWordWrap(true);
    QLineEdit username(usernameEdit_->text().trimmed()), code, password, confirm;
    username.setMaxLength(80);
    code.setEchoMode(QLineEdit::Password);
    password.setEchoMode(QLineEdit::Password);
    confirm.setEchoMode(QLineEdit::Password);
    form.addRow(&help);
    form.addRow("Username", &username);
    form.addRow("Recovery code", &code);
    form.addRow("New password", &password);
    form.addRow("Confirm password", &confirm);
    QDialogButtonBox buttons(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
    form.addRow(&buttons);
    connect(&buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    connect(&buttons, &QDialogButtonBox::accepted, &dialog, [&] {
        const QString key = code.text().trimmed().toLower();
        QString error = passwordPolicyError(password.text());
        if (error.isEmpty() && password.text() != confirm.text()) error = "The new passwords must match.";
        if (username.text().trimmed().isEmpty() || !QRegularExpression("^[0-9a-f]{40}$").match(key).hasMatch())
            error = "Please enter your username and the 40-character recovery code.";
        if (error.isEmpty()) {
            try {
                DatabaseManager db(DatabaseConfig::load());
                if (!db.connect(&error)) throw std::runtime_error("database unavailable");
                const QString hash = makePasswordHash(password.text());
                if (hash.isEmpty()) throw std::runtime_error("hash unavailable");
                const auto digest = QCryptographicHash::hash(key.toLatin1(), QCryptographicHash::Sha256).toHex();
                std::unique_ptr<sql::PreparedStatement> stmt(db.connection().prepareStatement(
                    "UPDATE app_users SET password_hash=?, recovery_hash=NULL, password_changed_at=NOW(), "
                    "failed_login_count=0, locked_until=NULL WHERE username=? AND is_active=TRUE AND recovery_hash=? "
                    "AND (role <> 'STUDENT' OR EXISTS (SELECT 1 FROM students s WHERE s.app_user_id=app_users.user_id AND s.status='ACTIVE'))"));
                stmt->setString(1, hash.toStdString());
                stmt->setString(2, username.text().trimmed().toStdString());
                stmt->setString(3, digest.toStdString());
                if (stmt->executeUpdate() != 1) error = "Recovery failed. Check the username and unused code, or contact the administrator.";
            } catch (const std::exception &) {
                error = "Password recovery is unavailable. Ask the administrator to check the connection and the project review migration.";
            }
        }
        if (!error.isEmpty()) {
            QMessageBox::warning(&dialog, "Password reset", error);
            return;
        }
        dialog.accept();
    });
    if (dialog.exec() == QDialog::Accepted) {
        usernameEdit_->setText(username.text().trimmed());
        passwordEdit_->clear();
        passwordEdit_->setFocus();
        QMessageBox::information(this, "Password changed", "Sign in with your new password.");
    }
}

void AuthDialog::submit() {
    const QString username = usernameEdit_->text().trimmed();
    const QString password = passwordEdit_->text();
    if (username.isEmpty() || password.isEmpty()) {
        messageLabel_->setText(QStringLiteral("Enter both username and password."));
        setMessageErrorStyle(messageLabel_, true);
        return;
    }
    auto showBusy = [this](const QString &message) {
        submitButton_->setEnabled(false);
        submitButton_->setText(message);
        busyIndicator_->show();
        messageLabel_->setText(message);
        setMessageErrorStyle(messageLabel_, false);
        QApplication::processEvents(QEventLoop::ExcludeUserInputEvents);
    };
    auto clearBusy = [this]() {
        busyIndicator_->hide();
        submitButton_->setEnabled(true);
        submitButton_->setText(firstAdminRequired_
            ? QStringLiteral("Create administrator")
            : QStringLiteral("Sign in"));
    };
    if (firstAdminRequired_) {
        if (username.size() < 4 || username.contains(QRegularExpression("[^A-Za-z0-9_.-]"))) {
            messageLabel_->setText(QStringLiteral("Username must be 4–80 characters and use only letters, numbers, dot, underscore, or hyphen."));
            return;
        }
        const QString policyError = passwordPolicyError(password);
        if (!policyError.isEmpty()) {
            messageLabel_->setText(policyError);
            return;
        }
        if (password != confirmEdit_->text()) {
            messageLabel_->setText(QStringLiteral("Passwords do not match."));
            return;
        }
        QString error;
        showBusy(QStringLiteral("Creating account…"));
        const bool created = createFirstAdmin(username, password, &error);
        clearBusy();
        if (!created) { messageLabel_->setText(error); return; }
        firstAdminRequired_ = false;
        passwordEdit_->clear(); confirmEdit_->clear();
        updateMode(false);
        messageLabel_->setText(QStringLiteral("Administrator created. Sign in with the account you just created."));
        return;
    }
    QString error;
    showBusy(QStringLiteral("Signing in…"));
    const bool ok = authenticate(username, password, &error);
    clearBusy();
    if (!ok) {
        const QString shownError = error.isEmpty() ? QStringLiteral("Invalid username or password.") : error;
        messageLabel_->setText(shownError);
        setMessageErrorStyle(messageLabel_, true);
        passwordEdit_->clear();
        return;
    }
    QSettings settings;
    settings.setValue("login/rememberUsername", rememberUsernameCheck_->isChecked());
    if (rememberUsernameCheck_->isChecked()) settings.setValue("login/username", username);
    else settings.remove("login/username");
    issueRecoveryCode();
    authenticatedHash_.clear();
    accept();
}
