#pragma once

#include "models/User.h"

#include <optional>

// Holds the currently authenticated user for the running application instance.
// Services must check Session before performing privileged operations.
class Session
{
public:
    static Session &instance()
    {
        static Session s;
        return s;
    }

    void setUser(const User &user)
    {
        user_ = user;
        authenticated_ = true;
    }

    void clear()
    {
        user_ = User{};
        authenticated_ = false;
    }

    bool isAuthenticated() const noexcept { return authenticated_; }

    const User &user() const { return user_; }

    qint64 userId() const noexcept { return user_.id(); }
    qint64 studentId() const noexcept { return user_.studentId(); }

    UserRole role() const noexcept { return user_.role(); }

    bool isAdmin() const noexcept { return authenticated_ && user_.role() == UserRole::Admin; }
    bool isWarden() const noexcept { return authenticated_ && user_.role() == UserRole::Warden; }
    bool isStudent() const noexcept { return authenticated_ && user_.role() == UserRole::Student; }

    bool canManageStudents() const noexcept { return isAdmin() || isWarden(); }
    bool canManageRooms() const noexcept { return isAdmin() || isWarden(); }
    bool canAllocateRooms() const noexcept { return isAdmin() || isWarden(); }
    bool canRecordPayments() const noexcept { return isAdmin() || isWarden(); }
    bool canReviewComplaints() const noexcept { return isAdmin() || isWarden(); }
    bool canReviewLeave() const noexcept { return isAdmin() || isWarden(); }
    bool canManageVisitors() const noexcept { return isAdmin() || isWarden(); }
    bool canViewReports() const noexcept { return isAdmin() || isWarden(); }
    bool canManageUsers() const noexcept { return isAdmin(); }
    bool canBackupRestore() const noexcept { return isAdmin(); }

private:
    Session() = default;
    User user_;
    bool authenticated_ = false;
};
