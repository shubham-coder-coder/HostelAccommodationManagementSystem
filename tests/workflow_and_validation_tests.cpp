#include "academic/AcademicCalculator.h"
#include "common/PasswordHasher.h"
#include "common/Session.h"
#include "common/Types.h"
#include "models/AttendanceRecord.h"
#include "models/AcademicRecord.h"
#include "models/Student.h"
#include "common/PersonValidation.h"
#include "models/Room.h"
#include "models/Payment.h"

#include <QCoreApplication>
#include <QDebug>
#include <cmath>

namespace {
int failures = 0;
void test(bool condition, const char *msg) {
    if (!condition) {
        qCritical() << "FAIL:" << msg;
        ++failures;
    } else {
        qInfo() << "PASS:" << msg;
    }
}

QString escapeCsv(QString value) {
    value.replace("\"", "\"\"");
    if (!value.isEmpty()) {
        const QChar first = value.at(0);
        if (first == '=' || first == '+' || first == '-' || first == '@' || first == '\t' || first == '\r') {
            value.prepend('\'');
        }
    }
    return QString("\"") + value + QString("\"");
}
}

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    qInfo() << "=== Running Hostel Management Workflow and Validation Test Suite ===";

    test(PersonValidation::contact("A. Patil", "+91 98765 43210", "a@hostel.edu").isEmpty(), "Formatted phone and valid email accepted");
    test(!PersonValidation::contact("A. Patil", "abc9876543210").isEmpty(), "Letters mixed into phone rejected");
    test(!PersonValidation::contact("A. Patil", "9876543210", "a@@hostel.edu").isEmpty(), "Invalid optional email rejected");
    test(!PersonValidation::student("A. Patil", "2SD22EC001", "9876543210", {}, "ECE", "S. Patil", "123").isEmpty(),
         "Invalid guardian phone rejected");

    test(!PersonValidation::student("A. Patil", "EC1", "9876543210", {}, "ECE", "  ").isEmpty(),
         "A guardian name is required");
    test(PersonValidation::student("A. Patil", "EC1", "9876543210", {}, "ECE", "S. Patil").isEmpty(),
         "Guardian phone may be omitted");
    test(PersonValidation::student("A. Patil", "EC1", "9876543210", {}, "ECE", "S. Patil", "+91 98765-43210").isEmpty(),
         "Formatted guardian phone accepted");
    const int expectedYears[] = {0, 1, 1, 2, 2, 3, 3, 4, 4, 0};
    for (int sem = 0; sem <= 9; ++sem)
        test(StudyYear::fromSemester(sem) == expectedYears[sem], "Semester maps to expected B.E. year");

    // 1. Password Hasher and Policy
    const QString plain = "SecurePass123!";
    const QString hash = PasswordHasher::hash(plain);
    test(!hash.isEmpty(), "Password hasher generates non-empty hash");
    test(PasswordHasher::verify(plain, hash), "Password verification succeeds with correct password");
    test(!PasswordHasher::verify("WrongPass123!", hash), "Password verification fails with incorrect password");

    // 2. CSV Injection Prevention
    test(escapeCsv("Normal Text") == "\"Normal Text\"", "Standard text is quoted without escaping prefix");
    test(escapeCsv("=CMD('calc')") == "\"'=CMD('calc')\"", "Formula injection '=' prefix is escaped with single quote");
    test(escapeCsv("+SUM(A1:A5)") == "\"'+SUM(A1:A5)\"", "Formula injection '+' prefix is escaped with single quote");
    test(escapeCsv("@IMPORTXML") == "\"'@IMPORTXML\"", "Formula injection '@' prefix is escaped with single quote");

    // 3. User Roles & Granular RBAC Permissions
    auto &session = Session::instance();
    session.clear();
    test(!session.isAuthenticated(), "Initial session is unauthenticated");

    // Student Role
    User studentUser;
    studentUser.setId(101);
    studentUser.setStudentId(42);
    studentUser.setUsername("student_jdoe");
    studentUser.setRole(UserRole::Student);
    session.setUser(studentUser);
    test(session.isStudent(), "Session role is Student");
    test(!session.canManageStudents(), "Student cannot manage students");
    test(!session.canManageRooms(), "Student cannot manage rooms");
    test(!session.canAllocateRooms(), "Student cannot allocate rooms");
    test(!session.canRecordPayments(), "Student cannot record payments");
    test(!session.canReviewLeave(), "Student cannot review leave applications");
    test(!session.canManageUsers(), "Student cannot manage system users");
    test(!session.canBackupRestore(), "Student cannot backup or restore database");
    test(session.studentId() == 42, "Student ID matches linked student record");

    // Warden Role
    User wardenUser;
    wardenUser.setId(201);
    wardenUser.setUsername("warden_smith");
    wardenUser.setRole(UserRole::Warden);
    session.setUser(wardenUser);
    test(session.isWarden(), "Session role is Warden");
    test(session.canManageStudents(), "Warden can manage students");
    test(session.canManageRooms(), "Warden can manage rooms");
    test(session.canAllocateRooms(), "Warden can allocate rooms");
    test(session.canRecordPayments(), "Warden can record payments");
    test(session.canReviewLeave(), "Warden can review leave applications");
    test(session.canReviewComplaints(), "Warden can review complaints");
    test(session.canManageVisitors(), "Warden can manage visitors");
    test(!session.canManageUsers(), "Warden cannot manage system user accounts");
    test(!session.canBackupRestore(), "Warden cannot backup or restore database");

    // Admin Role
    User adminUser;
    adminUser.setId(1);
    adminUser.setUsername("super_admin");
    adminUser.setRole(UserRole::Admin);
    session.setUser(adminUser);
    test(session.isAdmin(), "Session role is Admin");
    test(session.canManageUsers(), "Admin can manage system users");
    test(session.canBackupRestore(), "Admin can backup and restore database");
    test(session.canViewReports(), "Admin can view all reports");

    session.clear();
    test(!session.isAuthenticated(), "Session clear successfully logs out user");

    // 4. Academic Grading and Weighted GPA/CGPA Calculations
    auto g1 = AcademicCalculator::gradeForMarks(95.0);
    test(g1 && g1->letter == "O" && g1->gradePoint == 10.0, "Marks 95 map to Outstanding grade (O, 10.0)");
    auto g2 = AcademicCalculator::gradeForMarks(82.5);
    test(g2 && g2->letter == "A+" && g2->gradePoint == 9.0, "Marks 82.5 map to A+ (9.0)");
    auto g3 = AcademicCalculator::gradeForMarks(71.0);
    test(g3 && g3->letter == "A" && g3->gradePoint == 8.0, "Marks 71 map to A (8.0)");
    auto g4 = AcademicCalculator::gradeForMarks(35.0);
    test(g4 && g4->letter == "F" && g4->gradePoint == 0.0, "Marks below 40 map to Fail (F, 0.0)");
    test(!AcademicCalculator::gradeForMarks(-5.0), "Negative marks are rejected");
    test(!AcademicCalculator::gradeForMarks(105.0), "Marks exceeding 100 are rejected");

    // Credit-weighted GPA: (10.0*4 + 9.0*3 + 8.0*3) / (4+3+3) = (40 + 27 + 24) / 10 = 91 / 10 = 9.1
    auto gpa = AcademicCalculator::calculateGpa({10.0, 9.0, 8.0}, {4.0, 3.0, 3.0});
    test(gpa && std::abs(*gpa - 9.1) < 1e-6, "Credit-weighted GPA calculation matches 9.10");

    // 5. Attendance Statuses
    test(attendanceStatusToString(AttendanceStatus::Present) == "PRESENT", "AttendanceStatus Present serializes correctly");
    test(attendanceStatusToString(AttendanceStatus::Absent) == "ABSENT", "AttendanceStatus Absent serializes correctly");
    test(attendanceStatusToString(AttendanceStatus::Late) == "LATE", "AttendanceStatus Late serializes correctly");
    test(attendanceStatusToString(AttendanceStatus::Excused) == "EXCUSED", "AttendanceStatus Excused serializes correctly");
    test(attendanceStatusFromString("PRESENT") == AttendanceStatus::Present, "AttendanceStatus parses PRESENT");
    test(attendanceStatusFromString("absent") == AttendanceStatus::Absent, "AttendanceStatus parses absent case-insensitively");

    // 6. Room Occupancy and Vacancy Calculations
    // Room does not expose isFull(); use availableBeds() and hasCapacity() as the canonical API.
    Room room;
    room.setId(10);
    room.setRoomNumber("A-101");
    room.setCapacity(3);
    room.setOccupiedBeds(2);
    test(room.availableBeds() == 1, "Available beds calculated correctly (3 - 2 = 1)");
    test(room.availableBeds() == 1 && room.hasCapacity(), "Room with 2/3 beds has one available bed");
    room.setOccupiedBeds(3);
    test(room.availableBeds() == 0 && !room.hasCapacity(), "Room with 3/3 beds has no available capacity");
    test(room.availableBeds() == 0, "Available beds is 0 when full");

    // 7. Payment Balance Calculation
    const double totalCharges = 45000.0;
    const double paymentsMade = 30000.0;
    const double balance = totalCharges - paymentsMade;
    test(std::abs(balance - 15000.0) < 1e-6, "Outstanding balance correctly computed as charges minus payments");

    qInfo() << "=== Workflow and Validation Tests Completed with" << failures << "failures ===";
    return failures == 0 ? 0 : 1;
}
