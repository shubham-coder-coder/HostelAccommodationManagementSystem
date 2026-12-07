#include "repositories/AttendanceRepository.h"

#include <cstdint>
#include <memory>

namespace {
QString sqlError(const sql::SQLException &ex)
{
    (void)ex;
    return QStringLiteral("Database operation failed. Please try again or contact an administrator.");
}

AttendanceRecord mapRow(sql::ResultSet &rs)
{
    AttendanceRecord record;
    record.id = static_cast<qint64>(rs.getUInt64("attendance_id"));
    record.studentId = static_cast<qint64>(rs.getUInt64("student_id"));
    record.date = QDate::fromString(QString::fromStdString(rs.getString("attendance_date")), Qt::ISODate);
    record.status = attendanceStatusFromString(
        QString::fromStdString(rs.getString("attendance_status"))).value_or(AttendanceStatus::Absent);
    if (!rs.isNull("recorded_by"))
        record.recordedByUserId = static_cast<qint64>(rs.getUInt64("recorded_by"));
    if (!rs.isNull("notes")) record.notes = QString::fromStdString(rs.getString("notes"));
    record.studentName = QString::fromStdString(rs.getString("full_name"));
    record.studentUsn = QString::fromStdString(rs.getString("usn"));
    return record;
}
}

AttendanceRepository::AttendanceRepository(DatabaseManager &db) : db_(db) {}

bool AttendanceRepository::save(const AttendanceRecord &record, QString *error)
{
    if (record.studentId <= 0 || !record.date.isValid()) {
        if (error) *error = QStringLiteral("A valid student and attendance date are required.");
        return false;
    }
    try {
        if (!db_.isConnected() && !db_.connect(error)) return false;
        std::unique_ptr<sql::PreparedStatement> stmt(db_.connection().prepareStatement(
            "INSERT INTO attendance_records (student_id, attendance_date, attendance_status, recorded_by, notes) "
            "VALUES (?, ?, ?, ?, ?) ON DUPLICATE KEY UPDATE "
            "attendance_status = VALUES(attendance_status), recorded_by = VALUES(recorded_by), "
            "notes = VALUES(notes), updated_at = CURRENT_TIMESTAMP"));
        stmt->setUInt64(1, static_cast<uint64_t>(record.studentId));
        stmt->setString(2, record.date.toString(Qt::ISODate).toStdString());
        stmt->setString(3, attendanceStatusToString(record.status).toStdString());
        if (record.recordedByUserId && *record.recordedByUserId > 0)
            stmt->setUInt64(4, static_cast<uint64_t>(*record.recordedByUserId));
        else
            stmt->setNull(4, sql::DataType::BIGINT);
        if (record.notes.trimmed().isEmpty()) stmt->setNull(5, sql::DataType::VARCHAR);
        else stmt->setString(5, record.notes.trimmed().left(500).toStdString());
        stmt->executeUpdate();
        return true;
    } catch (const sql::SQLException &ex) {
        if (error) *error = sqlError(ex);
        return false;
    }
}

std::vector<AttendanceRecord> AttendanceRepository::listForDate(const QDate &date, QString *error)
{
    std::vector<AttendanceRecord> records;
    if (!date.isValid()) {
        if (error) *error = QStringLiteral("Attendance date is invalid.");
        return records;
    }
    try {
        if (!db_.isConnected() && !db_.connect(error)) return records;
        std::unique_ptr<sql::PreparedStatement> stmt(db_.connection().prepareStatement(
            "SELECT a.attendance_id, a.student_id, a.attendance_date, a.attendance_status, "
            "a.recorded_by, a.notes, s.full_name, s.usn FROM attendance_records a "
            "JOIN active_students s ON s.student_id = a.student_id "
            "WHERE a.attendance_date = ? ORDER BY s.full_name"));
        stmt->setString(1, date.toString(Qt::ISODate).toStdString());
        std::unique_ptr<sql::ResultSet> rs(stmt->executeQuery());
        while (rs->next()) records.push_back(mapRow(*rs));
    } catch (const sql::SQLException &ex) {
        if (error) *error = sqlError(ex);
    }
    return records;
}

std::vector<AttendanceRecord> AttendanceRepository::listForStudent(qint64 studentId, QString *error)
{
    std::vector<AttendanceRecord> records;
    if (studentId <= 0) {
        if (error) *error = QStringLiteral("Student ID must be positive.");
        return records;
    }
    try {
        if (!db_.isConnected() && !db_.connect(error)) return records;
        std::unique_ptr<sql::PreparedStatement> stmt(db_.connection().prepareStatement(
            "SELECT a.attendance_id, a.student_id, a.attendance_date, a.attendance_status, "
            "a.recorded_by, a.notes, s.full_name, s.usn FROM attendance_records a "
            "JOIN active_students s ON s.student_id = a.student_id "
            "WHERE a.student_id = ? ORDER BY a.attendance_date DESC LIMIT 366"));
        stmt->setUInt64(1, static_cast<uint64_t>(studentId));
        std::unique_ptr<sql::ResultSet> rs(stmt->executeQuery());
        while (rs->next()) records.push_back(mapRow(*rs));
    } catch (const sql::SQLException &ex) {
        if (error) *error = sqlError(ex);
    }
    return records;
}
