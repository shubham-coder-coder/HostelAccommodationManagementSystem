#include "services/RoomService.h"

#include "common/Session.h"

RoomService::RoomService(DatabaseManager &db)
    : db_(db)
    , repo_(db)
{
}

std::vector<Room> RoomService::listRooms(bool activeOnly, QString *error)
{
    if (!Session::instance().isAuthenticated()) {
        if (error) *error = QStringLiteral("Authentication required.");
        return {};
    }
    return repo_.listAll(activeOnly, error);
}

std::vector<Room> RoomService::listAvailableRooms(QString *error)
{
    if (!Session::instance().isAuthenticated()) {
        if (error) *error = QStringLiteral("Authentication required.");
        return {};
    }
    return repo_.listAvailable(error);
}

std::vector<Room> RoomService::searchRooms(const QString &query, QString *error)
{
    if (!Session::instance().isAuthenticated()) {
        if (error) *error = QStringLiteral("Authentication required.");
        return {};
    }
    return repo_.search(query, error);
}

std::optional<Room> RoomService::getById(qint64 id, QString *error)
{
    if (!Session::instance().isAuthenticated()) {
        if (error) *error = QStringLiteral("Authentication required.");
        return std::nullopt;
    }
    return repo_.findById(id, error);
}

bool RoomService::createRoom(Room &room, QString *error)
{
    if (!Session::instance().canManageRooms()) {
        if (error) *error = QStringLiteral("Not authorised to create rooms.");
        return false;
    }
    const QString ve = room.validationError();
    if (!ve.isEmpty()) {
        if (error) *error = ve;
        return false;
    }
    return repo_.insert(room, error);
}

bool RoomService::updateRoom(const Room &room, QString *error)
{
    if (!Session::instance().canManageRooms()) {
        if (error) *error = QStringLiteral("Not authorised to update rooms.");
        return false;
    }
    const QString ve = room.validationError();
    if (!ve.isEmpty()) {
        if (error) *error = ve;
        return false;
    }
    return repo_.update(room, error);
}
