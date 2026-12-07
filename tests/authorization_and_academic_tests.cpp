#include "common/Session.h"
#include "academic/AcademicCalculator.h"
#include "models/AttendanceRecord.h"
#include "models/AttendanceTableModel.h"

#include <QCoreApplication>
#include <QDebug>
#include <cmath>

namespace {
int failures = 0;
void check(bool condition, const char *message)
{
    if (!condition) { qCritical() << "FAIL:" << message; ++failures; }
    else qInfo() << "PASS:" << message;
}
}

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    auto &session = Session::instance();
    session.clear();
    check(!session.isAuthenticated() && !session.canManageStudents(), "unauthenticated session has no student-management permission");

    User student; student.setId(10); student.setUsername("student"); student.setPasswordHash("test-hash"); student.setRole(UserRole::Student);
    session.setUser(student);
    check(session.isStudent() && !session.canManageStudents() && !session.canManageRooms(), "student cannot manage student or room records");
    check(!session.canAllocateRooms() && !session.canRecordPayments() && !session.canReviewComplaints(), "student cannot allocate rooms, record payments, or review complaints");
    check(!session.canReviewLeave() && !session.canManageVisitors() && !session.canViewReports(), "student cannot review leave, manage visitors, or view reports");
    check(!session.canManageUsers() && !session.canBackupRestore(), "student cannot manage users or perform backup/restore");

    User warden; warden.setId(11); warden.setUsername("warden"); warden.setPasswordHash("test-hash"); warden.setRole(UserRole::Warden);
    session.setUser(warden);
    check(session.canManageStudents() && session.canManageRooms() && session.canAllocateRooms(), "warden can manage students, rooms, and allocations");
    check(session.canRecordPayments() && session.canReviewComplaints() && session.canReviewLeave(), "warden can handle payments, complaints, and leave reviews");
    check(session.canManageVisitors() && session.canViewReports(), "warden can manage visitors and view reports");
    check(!session.canManageUsers() && !session.canBackupRestore(), "warden cannot manage application users or backup/restore the database");

    User admin; admin.setId(1); admin.setUsername("admin"); admin.setPasswordHash("test-hash"); admin.setRole(UserRole::Admin);
    session.setUser(admin);
    check(session.isAdmin() && session.canManageStudents() && session.canManageRooms() && session.canAllocateRooms(), "admin can manage students, rooms, and allocations");
    check(session.canRecordPayments() && session.canReviewComplaints() && session.canReviewLeave(), "admin can handle payments, complaints, and leave reviews");
    check(session.canManageVisitors() && session.canViewReports(), "admin can manage visitors and view reports");
    check(session.canManageUsers() && session.canBackupRestore(), "admin can manage users and backup/restore the database");
    session.clear();
    check(!session.isAuthenticated() && !session.isAdmin(), "logout clears authorization state");

    const auto grade = AcademicCalculator::gradeForMarks(86.0);
    check(grade && grade->letter == QStringLiteral("A+") && grade->gradePoint == 9.0, "marks map to expected grade");
    check(!AcademicCalculator::gradeForMarks(101.0), "marks above 100 are rejected");
    const auto gpa = AcademicCalculator::calculateGpa({10.0, 8.0, 6.0}, {3.0, 4.0, 3.0});
    check(gpa && std::abs(*gpa - 8.0) < 1e-9, "GPA uses credit-weighted average");
    check(!AcademicCalculator::calculateGpa({8.0}, {0.0}), "zero-credit course is rejected");
    check(!AcademicCalculator::calculateGpa({}, {}), "empty course list is rejected");

    check(attendanceStatusToString(AttendanceStatus::Present) == QStringLiteral("PRESENT"),
          "attendance status serializes consistently");
    check(attendanceStatusFromString(QStringLiteral("late")) == AttendanceStatus::Late,
          "attendance status parsing is case-insensitive");
    check(!attendanceStatusFromString(QStringLiteral("HOLIDAY")),
          "unknown attendance status is rejected");

    AttendanceTableModel attendanceModel;
    AttendanceRecord attendance;
    attendance.studentId = 42;
    attendance.studentName = QStringLiteral("Test Student");
    attendance.studentUsn = QStringLiteral("TEST42");
    attendance.date = QDate(2026, 10, 15);
    attendance.status = AttendanceStatus::Present;
    attendance.notes = QStringLiteral("Recorded by test");
    attendanceModel.setRecords({attendance});
    check(attendanceModel.rowCount() == 1 && attendanceModel.columnCount() == AttendanceTableModel::ColumnCount,
          "attendance table model exposes the expected row and columns");
    check(attendanceModel.data(attendanceModel.index(0, AttendanceTableModel::StudentName)).toString() == QStringLiteral("Test Student"),
          "attendance table model maps student names for Qt views");
    check(attendanceModel.data(attendanceModel.index(0, AttendanceTableModel::Status)).toString() == QStringLiteral("PRESENT"),
          "attendance table model exposes a normalized status");
    check(attendanceModel.recordAt(0) != nullptr && attendanceModel.recordAt(1) == nullptr,
          "attendance table model safely resolves selected rows");

    return failures == 0 ? 0 : 1;
}
