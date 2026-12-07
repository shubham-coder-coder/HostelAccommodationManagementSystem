#pragma once

#include "database/DatabaseManager.h"
#include "models/User.h"
#include "repositories/UserRepository.h"

#include <optional>
#include <QString>

class AuthenticationService
{
public:
    explicit AuthenticationService(DatabaseManager &db);

    // Attempts login. On success, populates Session::instance() and returns the user.
    // On failure, returns nullopt and sets errorMessage.
    std::optional<User> login(const QString &username,
                              const QString &password,
                              QString *errorMessage = nullptr);

    void logout();

    // Refresh the current account from app_users before security-sensitive actions.
    // Clears the session if the account no longer exists or is inactive.
    bool revalidateSession(QString *errorMessage = nullptr);

    bool changePassword(qint64 userId,
                        const QString &currentPassword,
                        const QString &newPassword,
                        QString *errorMessage = nullptr);

private:
    DatabaseManager &db_;
    UserRepository userRepo_;
};
