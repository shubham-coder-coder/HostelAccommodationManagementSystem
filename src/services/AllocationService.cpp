#include "services/AllocationService.h"

#include "common/Session.h"
#include "database/Transaction.h"
#include "database/RoomOccupancy.h"
#include <algorithm>

AllocationService::AllocationService(DatabaseManager &db)
    : db_(db)
    , allocationRepo_(db)
    , roomRepo_(db)
    , studentRepo_(db)
{
}

bool AllocationService::allocateRoom(qint64 studentId, qint64 roomId, const QDate &date,
                                     const QString &notes, QString *errorMessage)
{
    if (!Session::instance().canAllocateRooms()) {
        if (errorMessage) *errorMessage = QStringLiteral("You are not authorised to allocate rooms.");
        return false;
    }

    QString err;
    auto student = studentRepo_.findById(studentId, &err);
    if (!student) {
        if (errorMessage) *errorMessage = err.isEmpty() ? QStringLiteral("Student not found.") : err;
        return false;
    }
    if (!student->isActiveStudent()) {
        if (errorMessage) *errorMessage = QStringLiteral("Only active students can be allocated a room.");
        return false;
    }

    if (allocationRepo_.findActiveByStudent(studentId)) {
        if (errorMessage) *errorMessage = QStringLiteral("Student already has an active room allocation.");
        return false;
    }

    auto room = roomRepo_.findById(roomId, &err);
    if (!room) {
        if (errorMessage) *errorMessage = err.isEmpty() ? QStringLiteral("Room not found.") : err;
        return false;
    }
    if (!room->hasCapacity()) {
        if (errorMessage) *errorMessage = QStringLiteral("Room has no available beds or is under maintenance.");
        return false;
    }

    try {
        if (!db_.isConnected() && !db_.connect(errorMessage)) return false;

        Transaction tx(db_.connection());

        RoomOccupancy::lockRoom(db_.connection(), roomId, true);
        RoomOccupancy::requireUnallocatedStudent(db_.connection(), studentId);

        Allocation allocation;
        allocation.setStudentId(studentId);
        allocation.setRoomId(roomId);
        allocation.setAllocationDate(date.isValid() ? date : QDate::currentDate());
        allocation.setStatus(AllocationStatus::Active);
        allocation.setAllocatedByUserId(Session::instance().userId());
        allocation.setNotes(notes);

        if (!allocationRepo_.insert(allocation, &err)) {
            if (errorMessage) *errorMessage = err;
            return false;
        }

        RoomOccupancy::recalculate(db_.connection(), roomId);

        tx.commit();
        return true;
    } catch (const sql::SQLException &ex) {
        if (errorMessage) *errorMessage = QStringLiteral("The allocation operation could not be completed. Please try again or contact the administrator.");
        return false;
    } catch (const std::runtime_error &ex) {
        if (errorMessage) *errorMessage = QString::fromUtf8(ex.what());
        return false;
    }
}

bool AllocationService::vacateRoom(qint64 studentId, const QDate &vacatedDate, QString *errorMessage)
{
    if (!Session::instance().canAllocateRooms()) {
        if (errorMessage) *errorMessage = QStringLiteral("You are not authorised to vacate rooms.");
        return false;
    }

    QString err;
    auto current = allocationRepo_.findActiveByStudent(studentId, &err);
    if (!current) {
        if (errorMessage) *errorMessage = QStringLiteral("Student has no active allocation.");
        return false;
    }

    try {
        if (!db_.isConnected() && !db_.connect(errorMessage)) return false;
        Transaction tx(db_.connection());

        const QDate date = vacatedDate.isValid() ? vacatedDate : QDate::currentDate();
        RoomOccupancy::vacate(db_.connection(), current->id(), current->roomId(),
                              date.toString(Qt::ISODate).toStdString());

        tx.commit();
        return true;
    } catch (const sql::SQLException &ex) {
        if (errorMessage) *errorMessage = QStringLiteral("The allocation operation could not be completed. Please try again or contact the administrator.");
        return false;
    } catch (const std::runtime_error &ex) {
        if (errorMessage) *errorMessage = QString::fromUtf8(ex.what());
        return false;
    }
}

bool AllocationService::transferRoom(qint64 studentId, qint64 newRoomId, const QDate &date,
                                     const QString &remarks, QString *errorMessage)
{
    if (!Session::instance().canAllocateRooms()) {
        if (errorMessage) *errorMessage = QStringLiteral("You are not authorised to transfer rooms.");
        return false;
    }

    QString err;
    auto current = allocationRepo_.findActiveByStudent(studentId, &err);
    if (!current) {
        if (errorMessage) *errorMessage = QStringLiteral("Student has no active allocation to transfer from.");
        return false;
    }
    if (current->roomId() == newRoomId) {
        if (errorMessage) *errorMessage = QStringLiteral("Student is already in that room.");
        return false;
    }

    auto newRoom = roomRepo_.findById(newRoomId, &err);
    if (!newRoom || !newRoom->hasCapacity()) {
        if (errorMessage) *errorMessage = QStringLiteral("Target room is not available.");
        return false;
    }

    try {
        if (!db_.isConnected() && !db_.connect(errorMessage)) return false;
        Transaction tx(db_.connection());

        const QDate transferDate = date.isValid() ? date : QDate::currentDate();

        const auto oldRoomId = current->roomId();
        for (const auto id : {std::min(oldRoomId, newRoomId), std::max(oldRoomId, newRoomId)})
            RoomOccupancy::lockRoom(db_.connection(), id, id == newRoomId);
        RoomOccupancy::vacate(db_.connection(), current->id(), oldRoomId,
                              transferDate.toString(Qt::ISODate).toStdString());

        RoomOccupancy::requireUnallocatedStudent(db_.connection(), studentId);

        // Allocate new
        Allocation allocation;
        allocation.setStudentId(studentId);
        allocation.setRoomId(newRoomId);
        allocation.setAllocationDate(transferDate);
        allocation.setStatus(AllocationStatus::Active);
        allocation.setAllocatedByUserId(Session::instance().userId());
        allocation.setNotes(remarks);
        if (!allocationRepo_.insert(allocation, &err)) {
            if (errorMessage) *errorMessage = err;
            return false;
        }

        RoomOccupancy::recalculate(db_.connection(), newRoomId);

        // Optional: record room_transfers row
        try {
            std::unique_ptr<sql::PreparedStatement> stmt(
                db_.connection().prepareStatement(
                    "INSERT INTO room_transfers "
                    "(student_id, previous_allocation_id, new_allocation_id, from_room_id, to_room_id, "
                    "remarks, processed_by_user_id) VALUES (?,?,?,?,?,?,?)"));
            stmt->setInt64(1, studentId);
            stmt->setInt64(2, current->id());
            stmt->setInt64(3, allocation.id());
            stmt->setInt64(4, current->roomId());
            stmt->setInt64(5, newRoomId);
            if (!remarks.isEmpty()) {
                stmt->setString(6, remarks.toStdString());
            } else {
                stmt->setNull(6, sql::DataType::VARCHAR);
            }
            stmt->setInt64(7, Session::instance().userId());
            stmt->executeUpdate();
        } catch (...) {
            // Non-fatal if transfer audit fails; main data is already consistent.
        }

        tx.commit();
        return true;
    } catch (const sql::SQLException &ex) {
        if (errorMessage) *errorMessage = QStringLiteral("The allocation operation could not be completed. Please try again or contact the administrator.");
        return false;
    } catch (const std::runtime_error &ex) {
        if (errorMessage) *errorMessage = QString::fromUtf8(ex.what());
        return false;
    }
}

std::vector<Allocation> AllocationService::listActiveAllocations(QString *error)
{
    if (!Session::instance().canAllocateRooms()) {
        if (error) *error = QStringLiteral("Not authorised to view all allocations.");
        return {};
    }
    return allocationRepo_.listActive(error);
}

std::optional<Allocation> AllocationService::currentAllocationForStudent(qint64 studentId, QString *error)
{
    const Session &session = Session::instance();
    if (!session.isAuthenticated()) {
        if (error) *error = QStringLiteral("Authentication required.");
        return std::nullopt;
    }
    if (session.isStudent()) {
        const auto ownStudent = studentRepo_.findByUserId(session.userId(), error);
        if (!ownStudent || ownStudent->id() != studentId) {
            if (error && error->isEmpty()) *error = QStringLiteral("Students may view only their own allocation.");
            return std::nullopt;
        }
    } else if (!session.canAllocateRooms()) {
        if (error) *error = QStringLiteral("Not authorised.");
        return std::nullopt;
    }
    return allocationRepo_.findActiveByStudent(studentId, error);
}
