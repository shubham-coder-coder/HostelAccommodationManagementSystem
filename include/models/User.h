#pragma once

#include "common/Types.h"

#include <QDateTime>
#include <QString>
#include <optional>

class User
{
public:
    User() = default;

    qint64 id() const noexcept { return id_; }
    void setId(qint64 id) noexcept { id_ = id; }

    QString username() const { return username_; }
    void setUsername(const QString &v) { username_ = v.trimmed(); }

    QString email() const { return email_; }
    void setEmail(const QString &v) { email_ = v.trimmed(); }

    // Password hash is intentionally not exposed via a public getter that
    // encourages casual use. Prefer authenticate() / setPasswordHash().
    QString passwordHash() const { return passwordHash_; }
    void setPasswordHash(const QString &hash) { passwordHash_ = hash; }

    UserRole role() const noexcept { return role_; }
    void setRole(UserRole role) noexcept { role_ = role; }

    bool isActive() const noexcept { return isActive_; }
    void setActive(bool active) noexcept { isActive_ = active; }

    QDateTime createdAt() const { return createdAt_; }
    void setCreatedAt(const QDateTime &dt) { createdAt_ = dt; }

    QDateTime updatedAt() const { return updatedAt_; }
    void setUpdatedAt(const QDateTime &dt) { updatedAt_ = dt; }

    std::optional<QDateTime> lastLoginAt() const { return lastLoginAt_; }
    void setLastLoginAt(const std::optional<QDateTime> &dt) { lastLoginAt_ = dt; }

    qint64 studentId() const noexcept { return studentId_; }
    void setStudentId(qint64 id) noexcept { studentId_ = id; }

    bool isValidForLogin() const
    {
        return id_ > 0 && isActive_ && !username_.isEmpty() && !passwordHash_.isEmpty();
    }

private:
    qint64 id_ = 0;
    qint64 studentId_ = 0;
    QString username_;
    QString email_;
    QString passwordHash_;
    UserRole role_ = UserRole::Student;
    bool isActive_ = true;
    QDateTime createdAt_;
    QDateTime updatedAt_;
    std::optional<QDateTime> lastLoginAt_;
};
