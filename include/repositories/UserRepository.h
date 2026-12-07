#pragma once

#include "database/DatabaseManager.h"
#include "models/User.h"

#include <optional>
#include <vector>

class UserRepository
{
public:
    explicit UserRepository(DatabaseManager &db);

    std::optional<User> findByUsername(const QString &username, QString *error = nullptr);
    std::optional<User> findById(qint64 userId, QString *error = nullptr);
    bool updateLastLogin(qint64 userId, QString *error = nullptr);
    bool isLoginLocked(qint64 userId, bool *locked, QString *error = nullptr);
    bool recordFailedLogin(qint64 userId, QString *error = nullptr);
    std::vector<User> listByRole(UserRole role, QString *error = nullptr);

private:
    User mapRow(sql::ResultSet &rs);
    DatabaseManager &db_;
};
