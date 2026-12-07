#include "services/AttendanceService.h"
#include "common/Session.h"

AttendanceService::AttendanceService(DatabaseManager &db) : repository_(db) {}

bool AttendanceService::record(AttendanceRecord record, QString *error)
{
    const Session &session = Session::instance();
    if (!session.canManageStudents()) {
        if (error) *error = QStringLiteral("You are not authorised to record attendance.");
        return false;
    }
    if (record.studentId <= 0 || !record.date.isValid()) {
        if (error) *error = QStringLiteral("Choose a valid student and date.");
        return false;
    }
    if (record.date > QDate::currentDate()) {
        if (error) *error = QStringLiteral("Attendance cannot be recorded for a future date.");
        return false;
    }
    if (record.notes.size() > 500) record.notes = record.notes.left(500);
    record.recordedByUserId = session.userId() > 0
        ? std::optional<qint64>(session.userId()) : std::nullopt;
    return repository_.save(record, error);
}

std::vector<AttendanceRecord> AttendanceService::forDate(const QDate &date, QString *error)
{
    if (!Session::instance().canManageStudents()) {
        if (error) *error = QStringLiteral("You are not authorised to view attendance records.");
        return {};
    }
    return repository_.listForDate(date, error);
}

std::vector<AttendanceRecord> AttendanceService::forStudent(qint64 studentId, QString *error)
{
    const Session &session = Session::instance();
    if (!session.canManageStudents()) {
        if (!session.isStudent() || session.studentId() != studentId) {
            if (error) *error = QStringLiteral("You are not authorised to view attendance records.");
            return {};
        }
    }
    return repository_.listForStudent(studentId, error);
}
