#include "services/AcademicService.h"
#include "common/Session.h"

AcademicService::AcademicService(DatabaseManager &db)
    : db_(db), repo_(std::make_unique<AcademicRepository>(db))
{
}

bool AcademicService::recordGrade(const AcademicRecord &record, QString *error)
{
    if (!Session::instance().canManageStudents()) {
        if (error) *error = "Unauthorized: Only Staff or Administrators can enter student grades.";
        return false;
    }
    return repo_->save(record, error);
}

std::vector<AcademicRecord> AcademicService::getRecordsForStudent(qint64 studentId, QString *error)
{
    const auto &session = Session::instance();
    if (!session.isAuthenticated()) {
        if (error) *error = QStringLiteral("Authentication required to view academic records.");
        return {};
    }
    if (studentId <= 0) {
        if (error) *error = QStringLiteral("A valid student ID is required.");
        return {};
    }
    if (session.isStudent()) {
        if (session.studentId() <= 0 || session.studentId() != studentId) {
            if (error) *error = QStringLiteral("Access denied: Students may only view their own academic records.");
            return {};
        }
    } else if (!session.canManageStudents()) {
        if (error) *error = QStringLiteral("Not authorised to view academic records.");
        return {};
    }
    return repo_->listForStudent(studentId, error);
}

std::vector<AcademicRecord> AcademicService::getAllRecords(QString *error)
{
    const auto &session = Session::instance();
    if (!session.isAuthenticated()) {
        if (error) *error = QStringLiteral("Authentication required to view academic records.");
        return {};
    }
    if (session.isStudent()) {
        if (session.studentId() <= 0) {
            if (error) *error = QStringLiteral("Your account is not linked to a student record.");
            return {};
        }
        return getRecordsForStudent(session.studentId(), error);
    }
    if (!session.canManageStudents()) {
        if (error) *error = QStringLiteral("Not authorised to view all academic records.");
        return {};
    }
    return repo_->listAll(error);
}

bool AcademicService::deleteGrade(qint64 recordId, QString *error)
{
    if (!Session::instance().canManageStudents()) {
        if (error) *error = "Unauthorized: Only Staff or Administrators can delete student grades.";
        return false;
    }
    return repo_->remove(recordId, error);
}

std::optional<double> AcademicService::calculateSemesterGpa(qint64 studentId, int semester, QString *error)
{
    const auto &session = Session::instance();
    if (!session.isAuthenticated()) {
        if (error) *error = QStringLiteral("Authentication required to calculate GPA.");
        return std::nullopt;
    }
    if (studentId <= 0 || semester <= 0) {
        if (error) *error = QStringLiteral("A valid student ID and semester are required.");
        return std::nullopt;
    }
    if (session.isStudent()) {
        if (session.studentId() <= 0 || session.studentId() != studentId) {
            if (error) *error = QStringLiteral("Access denied: Students may only calculate their own GPA.");
            return std::nullopt;
        }
    } else if (!session.canManageStudents()) {
        if (error) *error = QStringLiteral("Not authorised to calculate GPA.");
        return std::nullopt;
    }
    return repo_->calculateGpa(studentId, semester, error);
}

std::optional<double> AcademicService::calculateCumulativeGpa(qint64 studentId, QString *error)
{
    const auto &session = Session::instance();
    if (!session.isAuthenticated()) {
        if (error) *error = QStringLiteral("Authentication required to calculate CGPA.");
        return std::nullopt;
    }
    if (studentId <= 0) {
        if (error) *error = QStringLiteral("A valid student ID is required.");
        return std::nullopt;
    }
    if (session.isStudent()) {
        if (session.studentId() <= 0 || session.studentId() != studentId) {
            if (error) *error = QStringLiteral("Access denied: Students may only calculate their own CGPA.");
            return std::nullopt;
        }
    } else if (!session.canManageStudents()) {
        if (error) *error = QStringLiteral("Not authorised to calculate CGPA.");
        return std::nullopt;
    }
    return repo_->calculateCgpa(studentId, error);
}
