#include "repositories/VisitorRepository.h"
#include "common/Types.h"
#include <memory>

namespace {
QString sqlError(const sql::SQLException &ex)
{
    (void)ex;
    return QStringLiteral("Database operation failed. Please try again or contact an administrator.");
}
}

VisitorRepository::VisitorRepository(DatabaseManager &db) : db_(db) {}

VisitorEntry VisitorRepository::mapEntryRow(sql::ResultSet &rs)
{
    VisitorEntry e;
    e.setId(rs.getInt64("visitor_entry_id"));
    e.setVisitorId(rs.getInt64("visitor_id"));
    e.setStudentId(rs.getInt64("student_id"));
    e.setRelationshipToStudent(QString::fromStdString(rs.getString("relationship_to_student")));
    e.setPurpose(QString::fromStdString(rs.getString("purpose")));
    e.setEntryTime(QDateTime::fromString(
        QString::fromStdString(rs.getString("entry_time")), Qt::ISODate));
    if (!rs.isNull("exit_time"))
        e.setExitTime(QDateTime::fromString(
            QString::fromStdString(rs.getString("exit_time")), Qt::ISODate));
    if (auto s = visitorEntryStatusFromString(QString::fromStdString(rs.getString("status"))))
        e.setStatus(*s);
    try {
        if (!rs.isNull("visitor_name"))
            e.setVisitorName(QString::fromStdString(rs.getString("visitor_name")));
        if (!rs.isNull("phone"))
            e.setVisitorPhone(QString::fromStdString(rs.getString("phone")));
        if (!rs.isNull("full_name"))
            e.setStudentName(QString::fromStdString(rs.getString("full_name")));
        if (!rs.isNull("usn"))
            e.setStudentUsn(QString::fromStdString(rs.getString("usn")));
    } catch (...) {}
    return e;
}

bool VisitorRepository::registerVisit(const QString &visitorName, const QString &phone,
                                      qint64 studentId, const QString &relationship,
                                      const QString &purpose, const QString &notes,
                                      qint64 recordedByUserId, QString *error)
{
    try {
        // Insert or reuse visitor by phone
        qint64 visitorId = 0;
        {
            std::unique_ptr<sql::PreparedStatement> find(
                db_.connection().prepareStatement(
                    "SELECT visitor_id FROM visitors WHERE phone = ? LIMIT 1"));
            find->setString(1, phone.toStdString());
            std::unique_ptr<sql::ResultSet> frs(find->executeQuery());
            if (frs->next()) {
                visitorId = frs->getInt64(1);
            } else {
                std::unique_ptr<sql::PreparedStatement> ins(
                    db_.connection().prepareStatement(
                        "INSERT INTO visitors (visitor_name, phone) VALUES (?, ?)"));
                ins->setString(1, visitorName.toStdString());
                ins->setString(2, phone.toStdString());
                ins->executeUpdate();
                std::unique_ptr<sql::Statement> idSt(db_.connection().createStatement());
                std::unique_ptr<sql::ResultSet> idRs(idSt->executeQuery("SELECT LAST_INSERT_ID()"));
                if (idRs->next()) visitorId = idRs->getInt64(1);
            }
        }

        bool hasVisitDate = false;
        bool visitDateGenerated = false;
        std::unique_ptr<sql::PreparedStatement> dateColumn(db_.connection().prepareStatement(
            "SELECT GENERATION_EXPRESSION FROM INFORMATION_SCHEMA.COLUMNS WHERE TABLE_SCHEMA = DATABASE() "
            "AND TABLE_NAME = 'visitor_entries' AND COLUMN_NAME = 'visit_date'"));
        std::unique_ptr<sql::ResultSet> dateColumnRow(dateColumn->executeQuery());
        if (dateColumnRow->next()) {
            hasVisitDate = true;
            visitDateGenerated = !QString::fromStdString(dateColumnRow->getString("GENERATION_EXPRESSION")).trimmed().isEmpty();
        }
        dateColumnRow.reset();
        dateColumn.reset();
        const std::string insertSql = hasVisitDate && !visitDateGenerated
            ? "INSERT INTO visitor_entries (visitor_id, student_id, relationship_to_student, purpose, visit_date, entry_time, status, recorded_by_user_id, notes) VALUES (?, ?, ?, ?, CURRENT_DATE, CURRENT_TIMESTAMP, 'INSIDE', ?, ?)"
            : "INSERT INTO visitor_entries (visitor_id, student_id, relationship_to_student, purpose, entry_time, status, recorded_by_user_id, notes) VALUES (?, ?, ?, ?, CURRENT_TIMESTAMP, 'INSIDE', ?, ?)";
        std::unique_ptr<sql::PreparedStatement> st(db_.connection().prepareStatement(insertSql));
        st->setInt64(1, visitorId);
        st->setInt64(2, studentId);
        st->setString(3, relationship.toStdString());
        st->setString(4, purpose.toStdString());
        st->setInt64(5, recordedByUserId);
        if (notes.isEmpty())
            st->setNull(6, sql::DataType::VARCHAR);
        else
            st->setString(6, notes.toStdString());
        st->executeUpdate();
        return true;
    } catch (const sql::SQLException &ex) {
        if (error) *error = sqlError(ex);
        return false;
    }
}

bool VisitorRepository::recordExit(qint64 visitorEntryId, QString *error)
{
    try {
        std::unique_ptr<sql::PreparedStatement> st(db_.connection().prepareStatement(
            "UPDATE visitor_entries SET exit_time = NOW(), status = 'EXITED' "
            "WHERE visitor_entry_id = ? AND status = 'INSIDE'"));
        st->setInt64(1, visitorEntryId);
        const int n = st->executeUpdate();
        if (n == 0) {
            if (error) *error = QStringLiteral("Visitor entry not found or already exited.");
            return false;
        }
        return true;
    } catch (const sql::SQLException &ex) {
        if (error) *error = sqlError(ex);
        return false;
    }
}

std::vector<VisitorEntry> VisitorRepository::listCurrentlyInside(QString *error)
{
    std::vector<VisitorEntry> out;
    try {
        std::unique_ptr<sql::Statement> st(db_.connection().createStatement());
        std::unique_ptr<sql::ResultSet> rs(st->executeQuery(
            "SELECT ve.*, v.visitor_name, v.phone, s.full_name, s.usn "
            "FROM visitor_entries ve "
            "JOIN visitors v ON v.visitor_id = ve.visitor_id "
            "JOIN active_students s ON s.student_id = ve.student_id "
            "WHERE ve.status = 'INSIDE' ORDER BY ve.entry_time DESC"));
        while (rs->next()) out.push_back(mapEntryRow(*rs));
    } catch (const sql::SQLException &ex) {
        if (error) *error = sqlError(ex);
    }
    return out;
}

std::vector<VisitorEntry> VisitorRepository::listHistory(int limit, QString *error)
{
    std::vector<VisitorEntry> out;
    try {
        std::unique_ptr<sql::PreparedStatement> st(db_.connection().prepareStatement(
            "SELECT ve.*, v.visitor_name, v.phone, s.full_name, s.usn "
            "FROM visitor_entries ve "
            "JOIN visitors v ON v.visitor_id = ve.visitor_id "
            "JOIN active_students s ON s.student_id = ve.student_id "
            "ORDER BY ve.entry_time DESC LIMIT ?"));
        st->setInt(1, limit);
        std::unique_ptr<sql::ResultSet> rs(st->executeQuery());
        while (rs->next()) out.push_back(mapEntryRow(*rs));
    } catch (const sql::SQLException &ex) {
        if (error) *error = sqlError(ex);
    }
    return out;
}

std::vector<VisitorEntry> VisitorRepository::listByStudent(qint64 studentId, QString *error)
{
    std::vector<VisitorEntry> out;
    try {
        std::unique_ptr<sql::PreparedStatement> st(db_.connection().prepareStatement(
            "SELECT ve.*, v.visitor_name, v.phone, s.full_name, s.usn "
            "FROM visitor_entries ve "
            "JOIN visitors v ON v.visitor_id = ve.visitor_id "
            "JOIN active_students s ON s.student_id = ve.student_id "
            "WHERE ve.student_id = ? ORDER BY ve.entry_time DESC"));
        st->setInt64(1, studentId);
        std::unique_ptr<sql::ResultSet> rs(st->executeQuery());
        while (rs->next()) out.push_back(mapEntryRow(*rs));
    } catch (const sql::SQLException &ex) {
        if (error) *error = sqlError(ex);
    }
    return out;
}
