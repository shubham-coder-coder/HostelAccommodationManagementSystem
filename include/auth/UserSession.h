#pragma once
#include <QString>
#include <QtGlobal>

struct UserSession {
    quint64 userId = 0;
    QString username;
    QString role;
    quint64 studentId = 0; // Linked student_id when role is STUDENT

    bool isValid() const noexcept { return userId > 0 && !username.isEmpty() && !role.isEmpty(); }
    bool isAdmin() const noexcept { return role.compare("ADMIN", Qt::CaseInsensitive) == 0; }
    bool isWarden() const noexcept {
        return role.compare("WARDEN", Qt::CaseInsensitive) == 0 ||
               role.compare("STAFF", Qt::CaseInsensitive) == 0 ||
               role.compare("TEACHER", Qt::CaseInsensitive) == 0;
    }
    bool isStudent() const noexcept { return role.compare("STUDENT", Qt::CaseInsensitive) == 0; }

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
};
