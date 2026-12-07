#include "repositories/AcademicRepository.h"
#include "academic/AcademicCalculator.h"
#include <memory>

namespace {
AcademicRecord mapRow(sql::ResultSet &rs) {
    AcademicRecord r;
    r.recordId = static_cast<qint64>(rs.getUInt64("record_id"));
    r.studentId = static_cast<qint64>(rs.getUInt64("student_id"));
    r.studentName = QString::fromStdString(rs.getString("full_name"));
    r.studentUsn = QString::fromStdString(rs.getString("usn"));
    r.courseCode = QString::fromStdString(rs.getString("course_code"));
    r.courseName = QString::fromStdString(rs.getString("course_name"));
    r.credits = rs.getDouble("credits");
    r.marks = rs.getDouble("marks");
    r.gradePoint = rs.getDouble("grade_point");
    r.letterGrade = QString::fromStdString(rs.getString("letter_grade"));
    r.semester = rs.getInt("semester");
    r.academicYear = QString::fromStdString(rs.getString("academic_year"));
    r.recordedAt = QDateTime::fromString(QString::fromStdString(rs.getString("recorded_at")), "yyyy-MM-dd HH:mm:ss");
    return r;
}
}

AcademicRepository::AcademicRepository(DatabaseManager &db) : db_(db) {}

bool AcademicRepository::save(const AcademicRecord &record, QString *error)
{
    if (record.studentId <= 0 || record.courseCode.trimmed().isEmpty()) {
        if (error) *error = "Valid student and course code are required.";
        return false;
    }
    const auto grade = AcademicCalculator::gradeForMarks(record.marks);
    if (!grade) {
        if (error) *error = "Marks must be between 0.0 and 100.0.";
        return false;
    }

    try {
        if (!db_.isConnected() && !db_.connect(error)) return false;
        std::unique_ptr<sql::PreparedStatement> stmt(db_.connection().prepareStatement(
            "INSERT INTO academic_records (student_id, course_code, course_name, credits, marks, grade_point, letter_grade, semester, academic_year, recorded_by_user_id) "
            "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?) "
            "ON DUPLICATE KEY UPDATE course_name = VALUES(course_name), credits = VALUES(credits), marks = VALUES(marks), "
            "grade_point = VALUES(grade_point), letter_grade = VALUES(letter_grade), academic_year = VALUES(academic_year)"));
        stmt->setUInt64(1, static_cast<uint64_t>(record.studentId));
        stmt->setString(2, record.courseCode.trimmed().toUtf8().toStdString());
        stmt->setString(3, record.courseName.trimmed().toUtf8().toStdString());
        stmt->setDouble(4, record.credits);
        stmt->setDouble(5, record.marks);
        stmt->setDouble(6, grade->gradePoint);
        stmt->setString(7, grade->letter.toUtf8().toStdString());
        stmt->setInt(8, record.semester);
        stmt->setString(9, record.academicYear.trimmed().toUtf8().toStdString());
        if (record.recordedByUserId > 0) stmt->setUInt64(10, static_cast<uint64_t>(record.recordedByUserId));
        else stmt->setNull(10, sql::DataType::BIGINT);

        stmt->executeUpdate();
        return true;
    } catch (const sql::SQLException &e) {
        if (error) *error = QStringLiteral("Database operation failed. Please try again or contact an administrator.");
        return false;
    }
}

std::vector<AcademicRecord> AcademicRepository::listForStudent(qint64 studentId, QString *error)
{
    std::vector<AcademicRecord> records;
    try {
        if (!db_.isConnected() && !db_.connect(error)) return records;
        std::unique_ptr<sql::PreparedStatement> stmt(db_.connection().prepareStatement(
            "SELECT a.record_id, a.student_id, s.full_name, s.usn, a.course_code, a.course_name, a.credits, "
            "a.marks, a.grade_point, a.letter_grade, a.semester, a.academic_year, a.recorded_at "
            "FROM academic_records a JOIN active_students s ON s.student_id = a.student_id "
            "WHERE a.student_id = ? ORDER BY a.semester ASC, a.course_code ASC"));
        stmt->setUInt64(1, static_cast<uint64_t>(studentId));
        std::unique_ptr<sql::ResultSet> rs(stmt->executeQuery());
        while (rs->next()) {
            records.push_back(mapRow(*rs));
        }
    } catch (const sql::SQLException &e) {
        if (error) *error = QStringLiteral("Database operation failed. Please try again or contact an administrator.");
    }
    return records;
}

std::vector<AcademicRecord> AcademicRepository::listAll(QString *error)
{
    std::vector<AcademicRecord> records;
    try {
        if (!db_.isConnected() && !db_.connect(error)) return records;
        std::unique_ptr<sql::PreparedStatement> stmt(db_.connection().prepareStatement(
            "SELECT a.record_id, a.student_id, s.full_name, s.usn, a.course_code, a.course_name, a.credits, "
            "a.marks, a.grade_point, a.letter_grade, a.semester, a.academic_year, a.recorded_at "
            "FROM academic_records a JOIN active_students s ON s.student_id = a.student_id "
            "ORDER BY a.recorded_at DESC, a.record_id DESC LIMIT 1000"));
        std::unique_ptr<sql::ResultSet> rs(stmt->executeQuery());
        while (rs->next()) {
            records.push_back(mapRow(*rs));
        }
    } catch (const sql::SQLException &e) {
        if (error) *error = QStringLiteral("Database operation failed. Please try again or contact an administrator.");
    }
    return records;
}

bool AcademicRepository::remove(qint64 recordId, QString *error)
{
    try {
        if (!db_.isConnected() && !db_.connect(error)) return false;
        std::unique_ptr<sql::PreparedStatement> stmt(db_.connection().prepareStatement(
            "DELETE FROM academic_records WHERE record_id = ?"));
        stmt->setUInt64(1, static_cast<uint64_t>(recordId));
        stmt->executeUpdate();
        return true;
    } catch (const sql::SQLException &e) {
        if (error) *error = QStringLiteral("Database operation failed. Please try again or contact an administrator.");
        return false;
    }
}

std::optional<double> AcademicRepository::calculateGpa(qint64 studentId, int semester, QString *error)
{
    const auto records = listForStudent(studentId, error);
    QVector<double> gps;
    QVector<double> credits;
    for (const auto &r : records) {
        if (r.semester == semester) {
            gps.push_back(r.gradePoint);
            credits.push_back(r.credits);
        }
    }
    return AcademicCalculator::calculateGpa(gps, credits);
}

std::optional<double> AcademicRepository::calculateCgpa(qint64 studentId, QString *error)
{
    const auto records = listForStudent(studentId, error);
    QVector<double> gps;
    QVector<double> credits;
    for (const auto &r : records) {
        gps.push_back(r.gradePoint);
        credits.push_back(r.credits);
    }
    return AcademicCalculator::calculateGpa(gps, credits);
}
