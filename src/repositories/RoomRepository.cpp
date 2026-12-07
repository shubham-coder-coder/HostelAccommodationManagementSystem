#include "repositories/RoomRepository.h"

#include "common/Types.h"

#include <memory>

namespace {
QString sqlError(const sql::SQLException &ex)
{
    (void)ex;
    return QStringLiteral("Database operation failed. Please try again or contact an administrator.");
}
}

RoomRepository::RoomRepository(DatabaseManager &db)
    : db_(db)
{
}

Room RoomRepository::mapRow(sql::ResultSet &rs)
{
    Room r;
    r.setId(rs.getInt64("room_id"));
    r.setRoomNumber(QString::fromStdString(rs.getString("room_number")));
    r.setBlockName(QString::fromStdString(rs.getString("block_name")));
    r.setFloor(rs.getInt("floor"));
    r.setRoomType(roomTypeFromString(QString::fromStdString(rs.getString("room_type")))
                      .value_or(RoomType::Double));
    r.setCapacity(rs.getInt("capacity"));
    r.setOccupiedBeds(rs.getInt("occupied_beds"));
    r.setMonthlyFee(rs.getDouble("monthly_fee"));
    r.setStatus(roomStatusFromString(QString::fromStdString(rs.getString("status")))
                    .value_or(RoomStatus::Available));
    r.setActive(rs.getBoolean("is_active"));
    if (!rs.isNull("notes")) {
        r.setNotes(QString::fromStdString(rs.getString("notes")));
    }
    return r;
}

std::optional<Room> RoomRepository::findById(qint64 roomId, QString *error)
{
    try {
        if (!db_.isConnected() && !db_.connect(error)) return std::nullopt;
        std::unique_ptr<sql::PreparedStatement> stmt(
            db_.connection().prepareStatement("SELECT * FROM rooms WHERE room_id = ? LIMIT 1"));
        stmt->setInt64(1, roomId);
        std::unique_ptr<sql::ResultSet> rs(stmt->executeQuery());
        if (!rs->next()) return std::nullopt;
        return mapRow(*rs);
    } catch (const sql::SQLException &ex) {
        if (error) *error = sqlError(ex);
        return std::nullopt;
    }
}

std::vector<Room> RoomRepository::listAll(bool activeOnly, QString *error)
{
    std::vector<Room> result;
    try {
        if (!db_.isConnected() && !db_.connect(error)) return result;
        const char *sql = activeOnly
            ? "SELECT * FROM rooms WHERE is_active = TRUE ORDER BY block_name, room_number"
            : "SELECT * FROM rooms ORDER BY block_name, room_number";
        std::unique_ptr<sql::Statement> stmt(db_.connection().createStatement());
        std::unique_ptr<sql::ResultSet> rs(stmt->executeQuery(sql));
        while (rs->next()) result.push_back(mapRow(*rs));
    } catch (const sql::SQLException &ex) {
        if (error) *error = sqlError(ex);
    }
    return result;
}

std::vector<Room> RoomRepository::listAvailable(QString *error)
{
    std::vector<Room> result;
    try {
        if (!db_.isConnected() && !db_.connect(error)) return result;
        std::unique_ptr<sql::Statement> stmt(db_.connection().createStatement());
        std::unique_ptr<sql::ResultSet> rs(stmt->executeQuery(
            "SELECT * FROM rooms WHERE is_active = TRUE AND status != 'MAINTENANCE' "
            "AND occupied_beds < capacity ORDER BY block_name, room_number"));
        while (rs->next()) result.push_back(mapRow(*rs));
    } catch (const sql::SQLException &ex) {
        if (error) *error = sqlError(ex);
    }
    return result;
}

std::vector<Room> RoomRepository::search(const QString &query, QString *error)
{
    std::vector<Room> result;
    try {
        if (!db_.isConnected() && !db_.connect(error)) return result;
        std::unique_ptr<sql::PreparedStatement> stmt(
            db_.connection().prepareStatement(
                "SELECT * FROM rooms WHERE room_number LIKE ? OR block_name LIKE ? "
                "ORDER BY block_name, room_number LIMIT 200"));
        const std::string pattern = ("%" + query.trimmed() + "%").toStdString();
        stmt->setString(1, pattern);
        stmt->setString(2, pattern);
        std::unique_ptr<sql::ResultSet> rs(stmt->executeQuery());
        while (rs->next()) result.push_back(mapRow(*rs));
    } catch (const sql::SQLException &ex) {
        if (error) *error = sqlError(ex);
    }
    return result;
}

bool RoomRepository::insert(Room &room, QString *error)
{
    try {
        if (!db_.isConnected() && !db_.connect(error)) return false;
        std::unique_ptr<sql::PreparedStatement> stmt(
            db_.connection().prepareStatement(
                "INSERT INTO rooms (room_number, block_name, floor, room_type, capacity, "
                "occupied_beds, monthly_fee, status, is_active, notes) "
                "VALUES (?,?,?,?,?,?,?,?,?,?)"));
        int i = 1;
        stmt->setString(i++, room.roomNumber().toStdString());
        stmt->setString(i++, room.blockName().toStdString());
        stmt->setInt(i++, room.floor());
        stmt->setString(i++, roomTypeToString(room.roomType()).toStdString());
        stmt->setInt(i++, room.capacity());
        stmt->setInt(i++, room.occupiedBeds());
        stmt->setDouble(i++, room.monthlyFee());
        stmt->setString(i++, roomStatusToString(room.status()).toStdString());
        stmt->setBoolean(i++, room.isActive());
        if (!room.notes().isEmpty()) {
            stmt->setString(i++, room.notes().toStdString());
        } else {
            stmt->setNull(i++, sql::DataType::VARCHAR);
        }
        stmt->executeUpdate();
        std::unique_ptr<sql::Statement> idStmt(db_.connection().createStatement());
        std::unique_ptr<sql::ResultSet> idRs(idStmt->executeQuery("SELECT LAST_INSERT_ID()"));
        if (idRs->next()) room.setId(idRs->getInt64(1));
        return true;
    } catch (const sql::SQLException &ex) {
        if (error) *error = sqlError(ex);
        return false;
    }
}

bool RoomRepository::update(const Room &room, QString *error)
{
    try {
        if (!db_.isConnected() && !db_.connect(error)) return false;
        std::unique_ptr<sql::PreparedStatement> stmt(
            db_.connection().prepareStatement(
                "UPDATE rooms SET room_number=?, block_name=?, floor=?, room_type=?, capacity=?, "
                "monthly_fee=?, status=?, is_active=?, notes=? WHERE room_id=?"));
        int i = 1;
        stmt->setString(i++, room.roomNumber().toStdString());
        stmt->setString(i++, room.blockName().toStdString());
        stmt->setInt(i++, room.floor());
        stmt->setString(i++, roomTypeToString(room.roomType()).toStdString());
        stmt->setInt(i++, room.capacity());
        stmt->setDouble(i++, room.monthlyFee());
        stmt->setString(i++, roomStatusToString(room.status()).toStdString());
        stmt->setBoolean(i++, room.isActive());
        if (!room.notes().isEmpty()) {
            stmt->setString(i++, room.notes().toStdString());
        } else {
            stmt->setNull(i++, sql::DataType::VARCHAR);
        }
        stmt->setInt64(i++, room.id());
        stmt->executeUpdate();
        return true;
    } catch (const sql::SQLException &ex) {
        if (error) *error = sqlError(ex);
        return false;
    }
}

bool RoomRepository::updateOccupancy(qint64 roomId, int occupiedBeds, RoomStatus status, QString *error)
{
    try {
        if (!db_.isConnected() && !db_.connect(error)) return false;
        std::unique_ptr<sql::PreparedStatement> stmt(
            db_.connection().prepareStatement(
                "UPDATE rooms SET occupied_beds = ?, status = ? WHERE room_id = ?"));
        stmt->setInt(1, occupiedBeds);
        stmt->setString(2, roomStatusToString(status).toStdString());
        stmt->setInt64(3, roomId);
        stmt->executeUpdate();
        return true;
    } catch (const sql::SQLException &ex) {
        if (error) *error = sqlError(ex);
        return false;
    }
}
