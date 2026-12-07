#include "repositories/ComplaintRepository.h"
#include "common/Types.h"
#include <memory>

namespace {
QString sqlError(const sql::SQLException &ex)
{
    (void)ex;
    return QStringLiteral("Database operation failed. Please try again or contact an administrator.");
}
}

ComplaintRepository::ComplaintRepository(DatabaseManager &db) : db_(db) {}

Complaint ComplaintRepository::mapRow(sql::ResultSet &rs)
{
    Complaint c;
    c.setId(rs.getInt64("complaint_id"));
    c.setStudentId(rs.getInt64("student_id"));
    if (!rs.isNull("room_id")) c.setRoomId(rs.getInt64("room_id"));
    if (auto cat = complaintCategoryFromString(QString::fromStdString(rs.getString("category"))))
        c.setCategory(*cat);
    c.setDescription(QString::fromStdString(rs.getString("description")));
    c.setComplaintDate(QDateTime::fromString(
        QString::fromStdString(rs.getString("complaint_date")), Qt::ISODate));
    if (auto pr = complaintPriorityFromString(QString::fromStdString(rs.getString("priority"))))
        c.setPriority(*pr);
    if (auto st = complaintStatusFromString(QString::fromStdString(rs.getString("status"))))
        c.setStatus(*st);
    if (!rs.isNull("resolution_comment"))
        c.setResolutionComment(QString::fromStdString(rs.getString("resolution_comment")));
    try {
        if (!rs.isNull("full_name"))
            c.setStudentName(QString::fromStdString(rs.getString("full_name")));
        if (!rs.isNull("usn"))
            c.setStudentUsn(QString::fromStdString(rs.getString("usn")));
    } catch (...) {}
    return c;
}

std::optional<Complaint> ComplaintRepository::findById(qint64 complaintId, QString *error)
{
    try {
        std::unique_ptr<sql::PreparedStatement> st(db_.connection().prepareStatement(
            "SELECT c.*, s.full_name, s.usn FROM complaints c "
            "JOIN active_students s ON s.student_id = c.student_id WHERE c.complaint_id = ?"));
        st->setInt64(1, complaintId);
        std::unique_ptr<sql::ResultSet> rs(st->executeQuery());
        if (rs->next()) return mapRow(*rs);
        if (error) *error = QStringLiteral("Complaint not found.");
        return std::nullopt;
    } catch (const sql::SQLException &ex) {
        if (error) *error = sqlError(ex);
        return std::nullopt;
    }
}

std::vector<Complaint> ComplaintRepository::listAll(QString *error)
{
    std::vector<Complaint> out;
    try {
        std::unique_ptr<sql::Statement> st(db_.connection().createStatement());
        std::unique_ptr<sql::ResultSet> rs(st->executeQuery(
            "SELECT c.*, s.full_name, s.usn FROM complaints c "
            "JOIN active_students s ON s.student_id = c.student_id "
            "ORDER BY c.complaint_date DESC LIMIT 500"));
        while (rs->next()) out.push_back(mapRow(*rs));
    } catch (const sql::SQLException &ex) {
        if (error) *error = sqlError(ex);
    }
    return out;
}

std::vector<Complaint> ComplaintRepository::listByStudent(qint64 studentId, QString *error)
{
    std::vector<Complaint> out;
    try {
        std::unique_ptr<sql::PreparedStatement> st(db_.connection().prepareStatement(
            "SELECT c.*, s.full_name, s.usn FROM complaints c "
            "JOIN active_students s ON s.student_id = c.student_id "
            "WHERE c.student_id = ? ORDER BY c.complaint_date DESC"));
        st->setInt64(1, studentId);
        std::unique_ptr<sql::ResultSet> rs(st->executeQuery());
        while (rs->next()) out.push_back(mapRow(*rs));
    } catch (const sql::SQLException &ex) {
        if (error) *error = sqlError(ex);
    }
    return out;
}

std::vector<Complaint> ComplaintRepository::listByStatus(const QString &status, QString *error)
{
    std::vector<Complaint> out;
    try {
        std::unique_ptr<sql::PreparedStatement> st(db_.connection().prepareStatement(
            "SELECT c.*, s.full_name, s.usn FROM complaints c "
            "JOIN active_students s ON s.student_id = c.student_id "
            "WHERE c.status = ? ORDER BY c.complaint_date DESC"));
        st->setString(1, status.toStdString());
        std::unique_ptr<sql::ResultSet> rs(st->executeQuery());
        while (rs->next()) out.push_back(mapRow(*rs));
    } catch (const sql::SQLException &ex) {
        if (error) *error = sqlError(ex);
    }
    return out;
}

bool ComplaintRepository::insert(Complaint &complaint, QString *error)
{
    try {
        std::unique_ptr<sql::PreparedStatement> st(db_.connection().prepareStatement(
            "INSERT INTO complaints (student_id, room_id, category, description, "
            "priority, status) VALUES (?, ?, ?, ?, ?, 'SUBMITTED')"));
        st->setInt64(1, complaint.studentId());
        if (complaint.roomId())
            st->setInt64(2, *complaint.roomId());
        else
            st->setNull(2, sql::DataType::BIGINT);
        st->setString(3, complaintCategoryToString(complaint.category()).toStdString());
        st->setString(4, complaint.description().toStdString());
        st->setString(5, complaintPriorityToString(complaint.priority()).toStdString());
        st->executeUpdate();
        std::unique_ptr<sql::Statement> idSt(db_.connection().createStatement());
        std::unique_ptr<sql::ResultSet> idRs(idSt->executeQuery("SELECT LAST_INSERT_ID()"));
        if (idRs->next()) complaint.setId(idRs->getInt64(1));
        return true;
    } catch (const sql::SQLException &ex) {
        if (error) *error = sqlError(ex);
        return false;
    }
}

bool ComplaintRepository::updateStatus(qint64 complaintId, const QString &status,
                                       const QString &resolutionComment, QString *error)
{
    try {
        std::unique_ptr<sql::PreparedStatement> st(db_.connection().prepareStatement(
            "UPDATE complaints SET status = ?, resolution_comment = ? WHERE complaint_id = ?"));
        st->setString(1, status.toStdString());
        if (resolutionComment.isEmpty())
            st->setNull(2, sql::DataType::VARCHAR);
        else
            st->setString(2, resolutionComment.toStdString());
        st->setInt64(3, complaintId);
        st->executeUpdate();
        return true;
    } catch (const sql::SQLException &ex) {
        if (error) *error = sqlError(ex);
        return false;
    }
}
