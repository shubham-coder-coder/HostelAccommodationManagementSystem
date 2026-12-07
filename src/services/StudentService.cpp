#include "services/StudentService.h"

#include "common/Session.h"

StudentService::StudentService(DatabaseManager &db)
    : db_(db)
    , repo_(db)
{
}

std::vector<Student> StudentService::listStudents(bool activeOnly, QString *error)
{
    if (!Session::instance().canManageStudents()) {
        if (error) *error = QStringLiteral("Not authorised to list student records.");
        return {};
    }
    return repo_.listAll(activeOnly, error);
}

std::vector<Student> StudentService::searchStudents(const QString &query, QString *error)
{
    if (!Session::instance().canManageStudents()) {
        if (error) *error = QStringLiteral("Not authorised.");
        return {};
    }
    return repo_.search(query, error);
}

std::optional<Student> StudentService::getById(qint64 id, QString *error)
{
    const Session &session = Session::instance();
    if (!session.canManageStudents() && (!session.isStudent() || session.studentId() != id)) {
        if (error) *error = QStringLiteral("Not authorised to access another student's record.");
        return std::nullopt;
    }
    return repo_.findById(id, error);
}

std::optional<Student> StudentService::getByUserId(qint64 userId, QString *error)
{
    const Session &session = Session::instance();
    if (!session.isAuthenticated() || (!session.canManageStudents() && session.userId() != userId)) {
        if (error) *error = QStringLiteral("Not authorised to access this student record.");
        return std::nullopt;
    }
    return repo_.findByUserId(userId, error);
}

bool StudentService::createStudent(Student &student, QString *error)
{
    if (!Session::instance().canManageStudents()) {
        if (error) *error = QStringLiteral("Not authorised to create students.");
        return false;
    }
    const QString ve = student.validationError();
    if (!ve.isEmpty()) {
        if (error) *error = ve;
        return false;
    }
    if (repo_.findByUsn(student.usn())) {
        if (error) *error = QStringLiteral("A student with this USN already exists.");
        return false;
    }
    return repo_.insert(student, error);
}

bool StudentService::updateStudent(const Student &student, QString *error)
{
    if (!Session::instance().canManageStudents()) {
        if (error) *error = QStringLiteral("Not authorised to update students.");
        return false;
    }
    const QString ve = student.validationError();
    if (!ve.isEmpty()) {
        if (error) *error = ve;
        return false;
    }
    return repo_.update(student, error);
}

bool StudentService::deactivateStudent(qint64 studentId, QString *error)
{
    if (!Session::instance().canManageStudents()) {
        if (error) *error = QStringLiteral("Not authorised.");
        return false;
    }
    return repo_.setStatus(studentId, StudentStatus::Inactive, error);
}
