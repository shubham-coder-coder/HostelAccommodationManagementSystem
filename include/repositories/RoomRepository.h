#pragma once

#include "database/DatabaseManager.h"
#include "models/Room.h"

#include <optional>
#include <vector>
#include <QString>

class RoomRepository
{
public:
    explicit RoomRepository(DatabaseManager &db);

    std::optional<Room> findById(qint64 roomId, QString *error = nullptr);
    std::vector<Room> listAll(bool activeOnly = true, QString *error = nullptr);
    std::vector<Room> listAvailable(QString *error = nullptr);
    std::vector<Room> search(const QString &query, QString *error = nullptr);

    bool insert(Room &room, QString *error = nullptr);
    bool update(const Room &room, QString *error = nullptr);
    bool updateOccupancy(qint64 roomId, int occupiedBeds, RoomStatus status, QString *error = nullptr);

private:
    Room mapRow(sql::ResultSet &rs);
    DatabaseManager &db_;
};
