#include "repositories/LeaveRepository.h"
#include "common/Types.h"
#include <memory>

namespace {
QString sqlError(const sql::SQLException &ex)
{
    (void)ex;
    return QStringLiteral("Database operation failed. Please try again or contact an administrator.");
}
}

LeaveRepository::LeaveRepository(DatabaseManager &db) : db_(db) {}

LeaveRequest LeaveRepository::mapRow(sql::ResultSet &rs)
{
    LeaveRequest lr;
    lr.setId(rs.getInt64("leave_id"));
    lr.setStudentId(rs.getInt64("student_id"));
    lr.setFromDate(QDate::fromString(QString::fromStdString(rs.getString("from_date")), Qt::ISODate));
    lr.setToDate(QDate::fromString(QString::fromStdString(rs.getString("to_date")), Qt::ISODate));
    lr.setReason(QString::fromStdString(rs.getString("reason")));
    lr.setAppliedAt(QDateTime::fromString(
        QString::fromStdString(rs.getString("applied_at")), Qt::ISODate));
    if (auto s = leaveStatusFromString(QString::fromStdString(rs.getString("status"))))
        lr.setStatus(*s);
    if (!rs.isNull("approval_comment"))
        lr.setApprovalComment(QString::fromStdString(rs.getString("approval_comment")));
    try {
        if (!rs.isNull("full_name"))
            lr.setStudentName(QString::fromStdString(rs.getString("full_name")));
        if (!rs.isNull("usn"))
            lr.setStudentUsn(QString::fromStdString(rs.getString("usn")));
    } catch (...) {}
    return lr;
}

std::optional<LeaveRequest> LeaveRepository::findById(qint64 leaveId, QString *error)
{
    try {
        std::unique_ptr<sql::PreparedStatement> st(db_.connection().prepareStatement(
            "SELECT l.*, s.full_name, s.usn FROM leave_requests l "
            "JOIN active_students s ON s.student_id = l.student_id WHERE l.leave_id = ?"));
        st->setInt64(1, leaveId);
        std::unique_ptr<sql::ResultSet> rs(st->executeQuery());
        if (rs->next()) return mapRow(*rs);
        if (error) *error = QStringLiteral("Leave request not found.");
        return std::nullopt;
    } catch (const sql::SQLException &ex) {
        if (error) *error = sqlError(ex);
        return std::nullopt;
    }
}

std::vector<LeaveRequest> LeaveRepository::listAll(QString *error)
{
    std::vector<LeaveRequest> out;
    try {
        std::unique_ptr<sql::Statement> st(db_.connection().createStatement());
        std::unique_ptr<sql::ResultSet> rs(st->executeQuery(
            "SELECT l.*, s.full_name, s.usn FROM leave_requests l "
            "JOIN active_students s ON s.student_id = l.student_id "
            "ORDER BY l.applied_at DESC LIMIT 500"));
        while (rs->next()) out.push_back(mapRow(*rs));
    } catch (const sql::SQLException &ex) {
        if (error) *error = sqlError(ex);
    }
    return out;
}

std::vector<LeaveRequest> LeaveRepository::listByStudent(qint64 studentId, QString *error)
{
    std::vector<LeaveRequest> out;
    try {
        std::unique_ptr<sql::PreparedStatement> st(db_.connection().prepareStatement(
            "SELECT l.*, s.full_name, s.usn FROM leave_requests l "
            "JOIN active_students s ON s.student_id = l.student_id "
            "WHERE l.student_id = ? ORDER BY l.applied_at DESC"));
        st->setInt64(1, studentId);
        std::unique_ptr<sql::ResultSet> rs(st->executeQuery());
        while (rs->next()) out.push_back(mapRow(*rs));
    } catch (const sql::SQLException &ex) {
        if (error) *error = sqlError(ex);
    }
    return out;
}

std::vector<LeaveRequest> LeaveRepository::listPending(QString *error)
{
    std::vector<LeaveRequest> out;
    try {
        std::unique_ptr<sql::Statement> st(db_.connection().createStatement());
        std::unique_ptr<sql::ResultSet> rs(st->executeQuery(
            "SELECT l.*, s.full_name, s.usn FROM leave_requests l "
            "JOIN active_students s ON s.student_id = l.student_id "
            "WHERE l.status = 'PENDING' ORDER BY l.applied_at ASC"));
        while (rs->next()) out.push_back(mapRow(*rs));
    } catch (const sql::SQLException &ex) {
        if (error) *error = sqlError(ex);
    }
    return out;
}

bool LeaveRepository::insert(LeaveRequest &request, QString *error)
{
    try {
        std::unique_ptr<sql::PreparedStatement> st(db_.connection().prepareStatement(
            "INSERT INTO leave_requests (student_id, from_date, to_date, reason, status) "
            "VALUES (?, ?, ?, ?, 'PENDING')"));
        st->setInt64(1, request.studentId());
        st->setString(2, request.fromDate().toString(Qt::ISODate).toStdString());
        st->setString(3, request.toDate().toString(Qt::ISODate).toStdString());
        st->setString(4, request.reason().toStdString());
        st->executeUpdate();
        std::unique_ptr<sql::Statement> idSt(db_.connection().createStatement());
        std::unique_ptr<sql::ResultSet> idRs(idSt->executeQuery("SELECT LAST_INSERT_ID()"));
        if (idRs->next()) request.setId(idRs->getInt64(1));
        return true;
    } catch (const sql::SQLException &ex) {
        if (error) *error = sqlError(ex);
        return false;
    }
}

bool LeaveRepository::review(qint64 leaveId, const QString &status, const QString &comment,
                             qint64 reviewerUserId, QString *error)
{
    try {
        std::unique_ptr<sql::PreparedStatement> st(db_.connection().prepareStatement(
            "UPDATE leave_requests SET status = ?, approval_comment = ?, "
            "reviewed_by_user_id = ?, reviewed_at = NOW() "
            "WHERE leave_id = ? AND status = 'PENDING'"));
        st->setString(1, status.toStdString());
        if (comment.isEmpty())
            st->setNull(2, sql::DataType::VARCHAR);
        else
            st->setString(2, comment.toStdString());
        st->setInt64(3, reviewerUserId);
        st->setInt64(4, leaveId);
        const int n = st->executeUpdate();
        if (n == 0) {
            if (error) *error = QStringLiteral("Leave request not found or already reviewed.");
            return false;
        }
        return true;
    } catch (const sql::SQLException &ex) {
        if (error) *error = sqlError(ex);
        return false;
    }
}
