#include "services/LeaveService.h"
#include "common/Session.h"
#include "services/StudentService.h"

LeaveService::LeaveService(DatabaseManager &db)
    : db_(db), leaveRepo_(db) {}

bool LeaveService::submitRequest(qint64 studentId, const QDate &from, const QDate &to,
                                 const QString &reason, QString *error)
{
    const Session &session = Session::instance();
    if (!session.isAuthenticated()) {
        if (error) *error = QStringLiteral("Authentication required to submit leave.");
        return false;
    }
    if (!session.isStudent() && !session.canReviewLeave()) {
        if (error) *error = QStringLiteral("Not authorised to submit leave.");
        return false;
    }
    if (session.isStudent()) {
        const auto ownStudent = StudentService(db_).getByUserId(session.userId(), error);
        if (!ownStudent || ownStudent->id() != studentId) {
            if (error && error->isEmpty()) *error = QStringLiteral("Students may submit leave only for their own account.");
            return false;
        }
    }
    if (!from.isValid() || !to.isValid() || to < from) {
        if (error) *error = QStringLiteral("Invalid leave dates (to_date must be >= from_date).");
        return false;
    }
    if (reason.trimmed().isEmpty()) {
        if (error) *error = QStringLiteral("Leave reason is required.");
        return false;
    }
    LeaveRequest lr;
    lr.setStudentId(studentId);
    lr.setFromDate(from);
    lr.setToDate(to);
    lr.setReason(reason.trimmed());
    return leaveRepo_.insert(lr, error);
}

bool LeaveService::approve(qint64 leaveId, const QString &comment, QString *error)
{
    if (!Session::instance().canReviewLeave()) {
        if (error) *error = QStringLiteral("You are not authorised to approve leave.");
        return false;
    }
    return leaveRepo_.review(leaveId, QStringLiteral("APPROVED"), comment,
                             Session::instance().userId(), error);
}

bool LeaveService::reject(qint64 leaveId, const QString &comment, QString *error)
{
    if (!Session::instance().canReviewLeave()) {
        if (error) *error = QStringLiteral("You are not authorised to reject leave.");
        return false;
    }
    return leaveRepo_.review(leaveId, QStringLiteral("REJECTED"), comment,
                             Session::instance().userId(), error);
}

std::vector<LeaveRequest> LeaveService::listAll(QString *error)
{
    if (!Session::instance().canReviewLeave()) {
        if (error) *error = QStringLiteral("Not authorised to view all leave requests.");
        return {};
    }
    return leaveRepo_.listAll(error);
}

std::vector<LeaveRequest> LeaveService::listPending(QString *error)
{
    if (!Session::instance().canReviewLeave()) {
        if (error) *error = QStringLiteral("Not authorised to view pending leave requests.");
        return {};
    }
    return leaveRepo_.listPending(error);
}

std::vector<LeaveRequest> LeaveService::listByStudent(qint64 studentId, QString *error)
{
    const Session &session = Session::instance();
    if (!session.isAuthenticated()) {
        if (error) *error = QStringLiteral("Authentication required.");
        return {};
    }
    if (session.isStudent()) {
        const auto ownStudent = StudentService(db_).getByUserId(session.userId(), error);
        if (!ownStudent || ownStudent->id() != studentId) {
            if (error && error->isEmpty()) *error = QStringLiteral("Students may view only their own leave requests.");
            return {};
        }
    }
    if (!session.isStudent() && !session.canReviewLeave()) {
        if (error) *error = QStringLiteral("Not authorised.");
        return {};
    }
    return leaveRepo_.listByStudent(studentId, error);
}
