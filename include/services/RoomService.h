#pragma once

#include "database/DatabaseManager.h"
#include "models/Room.h"
#include "repositories/RoomRepository.h"

#include <optional>
#include <vector>
#include <QString>

class RoomService
{
public:
    explicit RoomService(DatabaseManager &db);

    std::vector<Room> listRooms(bool activeOnly = true, QString *error = nullptr);
    std::vector<Room> listAvailableRooms(QString *error = nullptr);
    std::vector<Room> searchRooms(const QString &query, QString *error = nullptr);
    std::optional<Room> getById(qint64 id, QString *error = nullptr);

    bool createRoom(Room &room, QString *error = nullptr);
    bool updateRoom(const Room &room, QString *error = nullptr);

private:
    DatabaseManager &db_;
    RoomRepository repo_;
};
