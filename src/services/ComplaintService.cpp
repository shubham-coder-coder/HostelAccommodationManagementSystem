#include "services/ComplaintService.h"
#include <optional>
#include "common/Session.h"
#include "common/Types.h"
#include "services/StudentService.h"

ComplaintService::ComplaintService(DatabaseManager &db)
    : db_(db), complaintRepo_(db) {}

bool ComplaintService::submitComplaint(qint64 studentId, const QString &category,
                                       const QString &description, const QString &priority,
                                       std::optional<qint64> roomId, QString *error)
{
    const Session &session = Session::instance();
    if (!session.isAuthenticated()) {
        if (error) *error = QStringLiteral("Authentication required to submit a complaint.");
        return false;
    }
    if (!session.isStudent() && !session.canReviewComplaints()) {
        if (error) *error = QStringLiteral("Not authorised to submit complaints.");
        return false;
    }
    if (session.isStudent()) {
        const auto linkedStudent = StudentService(db_).getByUserId(session.userId(), error);
        if (!linkedStudent || linkedStudent->id() != studentId) {
            if (error && error->isEmpty()) *error = QStringLiteral("Students may submit complaints only for their own account.");
            return false;
        }
    }
    if (description.trimmed().isEmpty()) {
        if (error) *error = QStringLiteral("Complaint description is required.");
        return false;
    }
    auto cat = complaintCategoryFromString(category);
    if (!cat) {
        if (error) *error = QStringLiteral("Invalid complaint category.");
        return false;
    }
    auto pr = complaintPriorityFromString(priority.isEmpty() ? QStringLiteral("MEDIUM") : priority);
    if (!pr) {
        if (error) *error = QStringLiteral("Invalid priority.");
        return false;
    }

    Complaint c;
    c.setStudentId(studentId);
    c.setRoomId(roomId);
    c.setCategory(*cat);
    c.setDescription(description.trimmed());
    c.setPriority(*pr);
    c.setStatus(ComplaintStatus::Submitted);
    return complaintRepo_.insert(c, error);
}

bool ComplaintService::updateStatus(qint64 complaintId, const QString &status,
                                    const QString &resolutionComment, QString *error)
{
    if (!Session::instance().canReviewComplaints()) {
        if (error) *error = QStringLiteral("You are not authorised to update complaints.");
        return false;
    }
    if (!complaintStatusFromString(status)) {
        if (error) *error = QStringLiteral("Invalid complaint status.");
        return false;
    }
    return complaintRepo_.updateStatus(complaintId, status, resolutionComment, error);
}

std::vector<Complaint> ComplaintService::listAll(QString *error)
{
    if (!Session::instance().canReviewComplaints()) {
        if (error) *error = QStringLiteral("Not authorised to view all complaints.");
        return {};
    }
    return complaintRepo_.listAll(error);
}

std::vector<Complaint> ComplaintService::listByStudent(qint64 studentId, QString *error)
{
    const Session &session = Session::instance();
    if (!session.isAuthenticated()) {
        if (error) *error = QStringLiteral("Authentication required.");
        return {};
    }
    if (session.isStudent()) {
        const auto own = StudentService(db_).getByUserId(session.userId(), error);
        if (!own || own->id() != studentId) {
            if (error && error->isEmpty()) *error = QStringLiteral("Students may view only their own complaints.");
            return {};
        }
    } else if (!session.canReviewComplaints()) {
        if (error) *error = QStringLiteral("Not authorised.");
        return {};
    }
    return complaintRepo_.listByStudent(studentId, error);
}

std::vector<Complaint> ComplaintService::listOpen(QString *error)
{
    if (!Session::instance().canReviewComplaints()) {
        if (error) *error = QStringLiteral("Not authorised to view open complaints.");
        return {};
    }
    auto a = complaintRepo_.listByStatus(QStringLiteral("SUBMITTED"), error);
    auto b = complaintRepo_.listByStatus(QStringLiteral("IN_PROGRESS"), error);
    a.insert(a.end(), b.begin(), b.end());
    return a;
}
