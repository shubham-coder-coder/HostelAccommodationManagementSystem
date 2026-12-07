#pragma once

#include <mysql/jdbc.h>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <string>

namespace RoomOccupancy {
// The caller owns the transaction. Lock before making any allocation changes.
inline void lockRoom(sql::Connection &c, std::uint64_t roomId, bool requireSpace = false)
{
    std::unique_ptr<sql::PreparedStatement> st(c.prepareStatement(
        "SELECT capacity, occupied_beds, is_active, status FROM rooms WHERE room_id=? FOR UPDATE"));
    st->setUInt64(1, roomId);
    std::unique_ptr<sql::ResultSet> room(st->executeQuery());
    if (!room->next()) throw std::runtime_error("Room no longer exists.");
    if (requireSpace && (!room->getBoolean("is_active") || room->getString("status") == "MAINTENANCE"
                         || room->getInt("occupied_beds") >= room->getInt("capacity")))
        throw std::runtime_error("The room is no longer available for allocation.");
}

inline void requireUnallocatedStudent(sql::Connection &c, std::uint64_t studentId)
{
    // The student lock serializes requests for different rooms, even on older schemas.
    std::unique_ptr<sql::PreparedStatement> student(c.prepareStatement(
        "SELECT student_id FROM active_students WHERE student_id=? FOR UPDATE"));
    student->setUInt64(1, studentId);
    std::unique_ptr<sql::ResultSet> resident(student->executeQuery());
    if (!resident->next()) throw std::runtime_error("Student is no longer active.");
    std::unique_ptr<sql::PreparedStatement> active(c.prepareStatement(
        "SELECT allocation_id FROM allocations WHERE student_id=? AND status='ACTIVE' LIMIT 1 FOR UPDATE"));
    active->setUInt64(1, studentId);
    std::unique_ptr<sql::ResultSet> existing(active->executeQuery());
    if (existing->next())
        throw std::runtime_error("This student already has a room. Vacate the current room before allocating another.");
}

inline void recalculate(sql::Connection &c, std::uint64_t roomId)
{
    std::unique_ptr<sql::PreparedStatement> count(c.prepareStatement(
        "SELECT COUNT(*) FROM allocations WHERE room_id=? AND status='ACTIVE'"));
    count->setUInt64(1, roomId);
    std::unique_ptr<sql::ResultSet> rows(count->executeQuery());
    if (!rows->next()) throw std::runtime_error("Could not count the active allocations.");
    const int occupied = rows->getInt(1);

    std::unique_ptr<sql::PreparedStatement> update(c.prepareStatement(
        "UPDATE rooms SET occupied_beds=?, status=CASE WHEN status='MAINTENANCE' THEN 'MAINTENANCE' "
        "WHEN ?>=capacity THEN 'FULL' ELSE 'AVAILABLE' END WHERE room_id=?"));
    update->setInt(1, occupied);
    update->setInt(2, occupied);
    update->setUInt64(3, roomId);
    update->executeUpdate();
}

inline void vacate(sql::Connection &c, std::uint64_t allocationId, std::uint64_t roomId,
                   const std::string &date)
{
    lockRoom(c, roomId);
    std::unique_ptr<sql::PreparedStatement> vac(c.prepareStatement(
        "UPDATE allocations SET status='VACATED', vacated_date=? "
        "WHERE allocation_id=? AND room_id=? AND status='ACTIVE'"));
    vac->setString(1, date);
    vac->setUInt64(2, allocationId);
    vac->setUInt64(3, roomId);
    if (vac->executeUpdate() != 1)
        throw std::runtime_error("This allocation is no longer active in the selected room.");
    recalculate(c, roomId);
}
}
