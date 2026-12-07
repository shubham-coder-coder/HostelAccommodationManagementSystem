#include "repositories/AllocationRepository.h"

#include "common/Types.h"

#include <memory>

namespace {
QString sqlError(const sql::SQLException &ex)
{
    (void)ex;
    return QStringLiteral("Database operation failed. Please try again or contact an administrator.");
}
}

AllocationRepository::AllocationRepository(DatabaseManager &db)
    : db_(db)
{
}

Allocation AllocationRepository::mapRow(sql::ResultSet &rs, bool withJoins)
{
    Allocation a;
    a.setId(rs.getInt64("allocation_id"));
    a.setStudentId(rs.getInt64("student_id"));
    a.setRoomId(rs.getInt64("room_id"));
    a.setAllocationDate(QDate::fromString(
        QString::fromStdString(rs.getString("allocation_date")), Qt::ISODate));
    if (!rs.isNull("vacated_date")) {
        a.setVacatedDate(QDate::fromString(
            QString::fromStdString(rs.getString("vacated_date")), Qt::ISODate));
    }
    a.setStatus(allocationStatusFromString(QString::fromStdString(rs.getString("status")))
                    .value_or(AllocationStatus::Active));
    if (!rs.isNull("allocated_by_user_id")) {
        a.setAllocatedByUserId(rs.getInt64("allocated_by_user_id"));
    }
    if (!rs.isNull("notes")) {
        a.setNotes(QString::fromStdString(rs.getString("notes")));
    }
    if (withJoins) {
        try {
            if (!rs.isNull("full_name"))
                a.setStudentName(QString::fromStdString(rs.getString("full_name")));
            if (!rs.isNull("usn"))
                a.setStudentUsn(QString::fromStdString(rs.getString("usn")));
            if (!rs.isNull("block_name") && !rs.isNull("room_number")) {
                a.setRoomDisplay(QStringLiteral("%1 - %2")
                                     .arg(QString::fromStdString(rs.getString("block_name")),
                                          QString::fromStdString(rs.getString("room_number"))));
            }
        } catch (...) {
            // join columns may be absent
        }
    }
    return a;
}

std::optional<Allocation> AllocationRepository::findById(qint64 allocationId, QString *error)
{
    try {
        if (!db_.isConnected() && !db_.connect(error)) return std::nullopt;
        std::unique_ptr<sql::PreparedStatement> stmt(
            db_.connection().prepareStatement(
                "SELECT a.*, s.full_name, s.usn, r.block_name, r.room_number "
                "FROM allocations a "
                "JOIN active_students s ON s.student_id = a.student_id "
                "JOIN rooms r ON r.room_id = a.room_id "
                "WHERE a.allocation_id = ? LIMIT 1"));
        stmt->setInt64(1, allocationId);
        std::unique_ptr<sql::ResultSet> rs(stmt->executeQuery());
        if (!rs->next()) return std::nullopt;
        return mapRow(*rs, true);
    } catch (const sql::SQLException &ex) {
        if (error) *error = sqlError(ex);
        return std::nullopt;
    }
}

std::optional<Allocation> AllocationRepository::findActiveByStudent(qint64 studentId, QString *error)
{
    try {
        if (!db_.isConnected() && !db_.connect(error)) return std::nullopt;
        std::unique_ptr<sql::PreparedStatement> stmt(
            db_.connection().prepareStatement(
                "SELECT a.*, s.full_name, s.usn, r.block_name, r.room_number "
                "FROM allocations a "
                "JOIN active_students s ON s.student_id = a.student_id "
                "JOIN rooms r ON r.room_id = a.room_id "
                "WHERE a.student_id = ? AND a.status = 'ACTIVE' LIMIT 1"));
        stmt->setInt64(1, studentId);
        std::unique_ptr<sql::ResultSet> rs(stmt->executeQuery());
        if (!rs->next()) return std::nullopt;
        return mapRow(*rs, true);
    } catch (const sql::SQLException &ex) {
        if (error) *error = sqlError(ex);
        return std::nullopt;
    }
}

std::vector<Allocation> AllocationRepository::listActive(QString *error)
{
    std::vector<Allocation> result;
    try {
        if (!db_.isConnected() && !db_.connect(error)) return result;
        std::unique_ptr<sql::Statement> stmt(db_.connection().createStatement());
        std::unique_ptr<sql::ResultSet> rs(stmt->executeQuery(
            "SELECT a.*, s.full_name, s.usn, r.block_name, r.room_number "
            "FROM allocations a "
            "JOIN active_students s ON s.student_id = a.student_id "
            "JOIN rooms r ON r.room_id = a.room_id "
            "WHERE a.status = 'ACTIVE' ORDER BY a.allocation_date DESC"));
        while (rs->next()) result.push_back(mapRow(*rs, true));
    } catch (const sql::SQLException &ex) {
        if (error) *error = sqlError(ex);
    }
    return result;
}

std::vector<Allocation> AllocationRepository::listByStudent(qint64 studentId, QString *error)
{
    std::vector<Allocation> result;
    try {
        if (!db_.isConnected() && !db_.connect(error)) return result;
        std::unique_ptr<sql::PreparedStatement> stmt(
            db_.connection().prepareStatement(
                "SELECT a.*, s.full_name, s.usn, r.block_name, r.room_number "
                "FROM allocations a "
                "JOIN active_students s ON s.student_id = a.student_id "
                "JOIN rooms r ON r.room_id = a.room_id "
                "WHERE a.student_id = ? ORDER BY a.allocation_date DESC"));
        stmt->setInt64(1, studentId);
        std::unique_ptr<sql::ResultSet> rs(stmt->executeQuery());
        while (rs->next()) result.push_back(mapRow(*rs, true));
    } catch (const sql::SQLException &ex) {
        if (error) *error = sqlError(ex);
    }
    return result;
}

std::vector<Allocation> AllocationRepository::listByRoom(qint64 roomId, QString *error)
{
    std::vector<Allocation> result;
    try {
        if (!db_.isConnected() && !db_.connect(error)) return result;
        std::unique_ptr<sql::PreparedStatement> stmt(
            db_.connection().prepareStatement(
                "SELECT a.*, s.full_name, s.usn, r.block_name, r.room_number "
                "FROM allocations a "
                "JOIN active_students s ON s.student_id = a.student_id "
                "JOIN rooms r ON r.room_id = a.room_id "
                "WHERE a.room_id = ? AND a.status = 'ACTIVE' ORDER BY a.allocation_date"));
        stmt->setInt64(1, roomId);
        std::unique_ptr<sql::ResultSet> rs(stmt->executeQuery());
        while (rs->next()) result.push_back(mapRow(*rs, true));
    } catch (const sql::SQLException &ex) {
        if (error) *error = sqlError(ex);
    }
    return result;
}

bool AllocationRepository::insert(Allocation &allocation, QString *error)
{
    try {
        if (!db_.isConnected() && !db_.connect(error)) return false;
        std::unique_ptr<sql::PreparedStatement> stmt(
            db_.connection().prepareStatement(
                "INSERT INTO allocations (student_id, room_id, allocation_date, status, "
                "allocated_by_user_id, notes) VALUES (?,?,?,?,?,?)"));
        int i = 1;
        stmt->setInt64(i++, allocation.studentId());
        stmt->setInt64(i++, allocation.roomId());
        stmt->setString(i++, allocation.allocationDate().toString(Qt::ISODate).toStdString());
        stmt->setString(i++, allocationStatusToString(allocation.status()).toStdString());
        if (allocation.allocatedByUserId()) {
            stmt->setInt64(i++, *allocation.allocatedByUserId());
        } else {
            stmt->setNull(i++, sql::DataType::BIGINT);
        }
        if (!allocation.notes().isEmpty()) {
            stmt->setString(i++, allocation.notes().toStdString());
        } else {
            stmt->setNull(i++, sql::DataType::VARCHAR);
        }
        stmt->executeUpdate();
        std::unique_ptr<sql::Statement> idStmt(db_.connection().createStatement());
        std::unique_ptr<sql::ResultSet> idRs(idStmt->executeQuery("SELECT LAST_INSERT_ID()"));
        if (idRs->next()) allocation.setId(idRs->getInt64(1));
        return true;
    } catch (const sql::SQLException &ex) {
        if (error) *error = sqlError(ex);
        return false;
    }
}

bool AllocationRepository::vacate(qint64 allocationId, const QDate &vacatedDate, QString *error)
{
    try {
        if (!db_.isConnected() && !db_.connect(error)) return false;
        std::unique_ptr<sql::PreparedStatement> stmt(
            db_.connection().prepareStatement(
                "UPDATE allocations SET status = 'VACATED', vacated_date = ? "
                "WHERE allocation_id = ? AND status = 'ACTIVE'"));
        stmt->setString(1, vacatedDate.toString(Qt::ISODate).toStdString());
        stmt->setInt64(2, allocationId);
        const int rows = stmt->executeUpdate();
        return rows > 0;
    } catch (const sql::SQLException &ex) {
        if (error) *error = sqlError(ex);
        return false;
    }
}
