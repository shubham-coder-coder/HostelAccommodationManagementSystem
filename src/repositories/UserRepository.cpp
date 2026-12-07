#include "repositories/UserRepository.h"

#include <memory>

namespace {
QString sqlError(const sql::SQLException &ex)
{
    (void)ex;
    return QStringLiteral("Database operation failed. Please try again or contact an administrator.");
}

User mapAppUser(sql::ResultSet &rs)
{
    User user;
    user.setId(rs.getInt64("user_id"));
    user.setUsername(QString::fromStdString(rs.getString("username")));
    user.setPasswordHash(QString::fromStdString(rs.getString("password_hash")));
    const auto parsedRole = userRoleFromString(QString::fromStdString(rs.getString("role")));
    // Unknown roles are never granted privileges: map to Student/read-only.
    user.setRole(parsedRole.value_or(UserRole::Student));
    user.setActive(rs.getBoolean("is_active"));
    return user;
}
}

UserRepository::UserRepository(DatabaseManager &db) : db_(db) {}

User UserRepository::mapRow(sql::ResultSet &rs)
{
    return mapAppUser(rs);
}

std::optional<User> UserRepository::findByUsername(const QString &username, QString *error)
{
    try {
        if (!db_.isConnected() && !db_.connect(error)) return std::nullopt;
        // Authentication uses one canonical account table. Falling back to a
        // legacy `users` table can resurrect stale accounts or bypass lockout.
        std::unique_ptr<sql::PreparedStatement> stmt(db_.connection().prepareStatement(
            "SELECT user_id, username, password_hash, role, is_active "
            "FROM app_users WHERE username = ? LIMIT 1"));
        stmt->setString(1, username.trimmed().toUtf8().toStdString());
        std::unique_ptr<sql::ResultSet> rs(stmt->executeQuery());
        if (!rs->next()) return std::nullopt;
        return mapAppUser(*rs);
    } catch (const sql::SQLException &ex) {
        if (error) *error = sqlError(ex);
        return std::nullopt;
    }
}

std::optional<User> UserRepository::findById(qint64 userId, QString *error)
{
    try {
        if (!db_.isConnected() && !db_.connect(error)) return std::nullopt;
        std::unique_ptr<sql::PreparedStatement> stmt(db_.connection().prepareStatement(
            "SELECT user_id, username, password_hash, role, is_active "
            "FROM app_users WHERE user_id = ? LIMIT 1"));
        stmt->setInt64(1, userId);
        std::unique_ptr<sql::ResultSet> rs(stmt->executeQuery());
        if (!rs->next()) return std::nullopt;
        return mapAppUser(*rs);
    } catch (const sql::SQLException &ex) {
        if (error) *error = sqlError(ex);
        return std::nullopt;
    }
}

bool UserRepository::updateLastLogin(qint64 userId, QString *error)
{
    try {
        if (!db_.isConnected() && !db_.connect(error)) return false;
        std::unique_ptr<sql::PreparedStatement> stmt(db_.connection().prepareStatement(
            "UPDATE app_users SET failed_login_count = 0, locked_until = NULL "
            "WHERE user_id = ? AND is_active = TRUE"));
        stmt->setInt64(1, userId);
        return stmt->executeUpdate() == 1;
    } catch (const sql::SQLException &ex) {
        if (error) *error = sqlError(ex);
        return false;
    }
}

bool UserRepository::isLoginLocked(qint64 userId, bool *locked, QString *error)
{
    if (locked) *locked = false;
    try {
        if (!db_.isConnected() && !db_.connect(error)) return false;
        std::unique_ptr<sql::PreparedStatement> stmt(db_.connection().prepareStatement(
            "SELECT (locked_until IS NOT NULL AND locked_until > CURRENT_TIMESTAMP) AS is_locked "
            "FROM app_users WHERE user_id = ? AND is_active = TRUE LIMIT 1"));
        stmt->setInt64(1, userId);
        std::unique_ptr<sql::ResultSet> rs(stmt->executeQuery());
        if (!rs->next()) {
            if (error) *error = QStringLiteral("Account is unavailable.");
            return false;
        }
        if (locked) *locked = rs->getBoolean("is_locked");
        return true;
    } catch (const sql::SQLException &ex) {
        if (error) *error = sqlError(ex);
        return false;
    }
}

bool UserRepository::recordFailedLogin(qint64 userId, QString *error)
{
    try {
        if (!db_.isConnected() && !db_.connect(error)) return false;
        // Lock for 15 minutes after the fifth consecutive failed attempt. The
        // lock is evaluated before incrementing the counter in this statement.
        std::unique_ptr<sql::PreparedStatement> stmt(db_.connection().prepareStatement(
            "UPDATE app_users SET "
            "locked_until = CASE WHEN COALESCE(failed_login_count, 0) + 1 >= 5 "
            "THEN DATE_ADD(CURRENT_TIMESTAMP, INTERVAL 15 MINUTE) ELSE locked_until END, "
            "failed_login_count = COALESCE(failed_login_count, 0) + 1 "
            "WHERE user_id = ? AND is_active = TRUE"));
        stmt->setInt64(1, userId);
        return stmt->executeUpdate() == 1;
    } catch (const sql::SQLException &ex) {
        if (error) *error = sqlError(ex);
        return false;
    }
}

std::vector<User> UserRepository::listByRole(UserRole role, QString *error)
{
    std::vector<User> users;
    try {
        if (!db_.isConnected() && !db_.connect(error)) return users;
        std::unique_ptr<sql::PreparedStatement> stmt(db_.connection().prepareStatement(
            "SELECT user_id, username, password_hash, role, is_active FROM app_users "
            "WHERE is_active = TRUE AND ((? = 'ADMIN' AND role = 'ADMIN') OR "
            "(? = 'WARDEN' AND role IN ('STAFF','WARDEN','TEACHER')) OR "
            "(? = 'STUDENT' AND role = 'STUDENT')) ORDER BY username"));
        const QString roleValue = userRoleToString(role);
        stmt->setString(1, roleValue.toUtf8().toStdString());
        stmt->setString(2, roleValue.toUtf8().toStdString());
        stmt->setString(3, roleValue.toUtf8().toStdString());
        std::unique_ptr<sql::ResultSet> rs(stmt->executeQuery());
        while (rs->next()) users.push_back(mapAppUser(*rs));
    } catch (const sql::SQLException &ex) {
        if (error) *error = sqlError(ex);
    }
    return users;
}
