#include "services/AuthenticationService.h"

#include "common/PasswordHasher.h"
#include "common/Session.h"
#include <QRegularExpression>

AuthenticationService::AuthenticationService(DatabaseManager &db)
    : db_(db)
    , userRepo_(db)
{
}

std::optional<User> AuthenticationService::login(const QString &username,
                                                 const QString &password,
                                                 QString *errorMessage)
{
    // A new authentication attempt must never inherit privileges from an older session.
    // Clear first so even a failed re-login leaves the process unauthenticated.
    Session::instance().clear();

    if (username.trimmed().isEmpty() || password.isEmpty()) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("Username and password are required.");
        }
        return std::nullopt;
    }

    QString dbError;
    auto user = userRepo_.findByUsername(username.trimmed(), &dbError);
    if (!user) {
        // Keep unknown usernames indistinguishable from an incorrect password.
        // A non-empty repository error means lookup infrastructure failed, so use
        // a separate generic availability message without exposing SQL details.
        if (errorMessage) {
            *errorMessage = dbError.isEmpty()
                ? QStringLiteral("Invalid username or password.")
                : QStringLiteral("Unable to sign in right now. Please try again later.");
        }
        return std::nullopt;
    }

    if (!user->isActive()) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("Invalid username or password.");
        }
        return std::nullopt;
    }

    bool locked = false;
    QString lockError;
    if (!userRepo_.isLoginLocked(user->id(), &locked, &lockError)) {
        if (errorMessage) *errorMessage = QStringLiteral("Unable to verify account status. Please try again later.");
        return std::nullopt;
    }
    if (locked) {
        if (errorMessage) *errorMessage = QStringLiteral("Too many failed attempts. Try again in 15 minutes or contact an administrator.");
        return std::nullopt;
    }

    if (!PasswordHasher::verify(password, user->passwordHash())) {
        QString failureRecordError;
        if (!userRepo_.recordFailedLogin(user->id(), &failureRecordError)) {
            // Fail closed: do not silently continue when the lockout counter cannot
            // be updated, because doing so would disable brute-force protection.
            if (errorMessage) {
                *errorMessage = QStringLiteral("Unable to complete sign-in safely. Please try again later.");
            }
            return std::nullopt;
        }
        if (errorMessage) {
            *errorMessage = QStringLiteral("Invalid username or password.");
        }
        return std::nullopt;
    }

    QString loginUpdateError;
    if (!userRepo_.updateLastLogin(user->id(), &loginUpdateError)) {
        if (errorMessage) *errorMessage = QStringLiteral("Unable to complete sign-in. Please try again later.");
        return std::nullopt;
    }
    Session::instance().setUser(*user);
    return user;
}

void AuthenticationService::logout()
{
    Session::instance().clear();
}

bool AuthenticationService::revalidateSession(QString *errorMessage)
{
    auto &session = Session::instance();
    if (!session.isAuthenticated() || session.userId() <= 0) {
        session.clear();
        if (errorMessage) *errorMessage = QStringLiteral("Your session has expired. Please sign in again.");
        return false;
    }

    QString repositoryError;
    const auto currentUser = userRepo_.findById(session.userId(), &repositoryError);
    if (!currentUser || !currentUser->isActive() || !currentUser->isValidForLogin()) {
        // A missing, disabled, or malformed account must never retain cached privileges.
        session.clear();
        if (errorMessage) *errorMessage = QStringLiteral("Your account is no longer active. Please sign in again.");
        return false;
    }

    // Roles are refreshed from the canonical account table so a changed role cannot
    // remain cached in this session after this check succeeds.
    session.setUser(*currentUser);
    return true;
}

bool AuthenticationService::changePassword(qint64 userId,
                                           const QString &currentPassword,
                                           const QString &newPassword,
                                           QString *errorMessage)
{
    if (!revalidateSession(errorMessage)) return false;
    if (!Session::instance().isAuthenticated() || Session::instance().userId() != userId) {
        if (errorMessage) *errorMessage = QStringLiteral("You may change only your own password while signed in.");
        return false;
    }
    if (newPassword.length() < 12 || newPassword.trimmed() != newPassword ||
        !newPassword.contains(QRegularExpression(QStringLiteral("[A-Za-z]"))) ||
        !newPassword.contains(QRegularExpression(QStringLiteral("[0-9]")))) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("New password must be at least 12 characters, contain a letter and a number, and have no leading or trailing spaces.");
        }
        return false;
    }

    QString dbError;
    auto user = userRepo_.findById(userId, &dbError);
    if (!user) {
        // Avoid returning repository/SQL diagnostics through the user-facing
        // password-change flow. Keep details in restricted diagnostics instead.
        if (errorMessage) {
            *errorMessage = QStringLiteral("Unable to verify the account. Please try again later.");
        }
        return false;
    }

    if (!PasswordHasher::verify(currentPassword, user->passwordHash())) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("Current password is incorrect.");
        }
        return false;
    }

    const QString newHash = PasswordHasher::hash(newPassword);
    try {
        if (!db_.isConnected() && !db_.connect(errorMessage)) {
            return false;
        }
        std::unique_ptr<sql::PreparedStatement> stmt(
            db_.connection().prepareStatement(
                "UPDATE app_users SET password_hash = ?, password_changed_at = CURRENT_TIMESTAMP WHERE user_id = ? AND is_active = TRUE"));
        stmt->setString(1, newHash.toStdString());
        stmt->setInt64(2, userId);
        if (stmt->executeUpdate() != 1) {
            if (errorMessage) *errorMessage = QStringLiteral("No active account was updated.");
            return false;
        }
        // A password change is a security boundary. Re-authentication is required
        // before the process can perform any further privileged operation.
        Session::instance().clear();
        return true;
    } catch (const sql::SQLException &) {
        // SQL driver messages may expose table/column names or deployment
        // details. Return a safe message at this UI-facing service boundary.
        if (errorMessage) {
            *errorMessage = QStringLiteral("Unable to change the password right now. Please try again later.");
        }
        return false;
    }
}
