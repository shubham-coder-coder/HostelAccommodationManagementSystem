#pragma once

#include "common/Types.h"

#include <QDateTime>
#include <QString>

class Room
{
public:
    Room() = default;

    qint64 id() const noexcept { return id_; }
    void setId(qint64 id) noexcept { id_ = id; }

    QString roomNumber() const { return roomNumber_; }
    void setRoomNumber(const QString &v) { roomNumber_ = v.trimmed(); }

    QString blockName() const { return blockName_; }
    void setBlockName(const QString &v) { blockName_ = v.trimmed(); }

    int floor() const noexcept { return floor_; }
    void setFloor(int f) noexcept { floor_ = f; }

    RoomType roomType() const noexcept { return roomType_; }
    void setRoomType(RoomType t) noexcept { roomType_ = t; }

    int capacity() const noexcept { return capacity_; }
    void setCapacity(int c) noexcept { capacity_ = c; }

    int occupiedBeds() const noexcept { return occupiedBeds_; }
    void setOccupiedBeds(int o) noexcept { occupiedBeds_ = o; }

    double monthlyFee() const noexcept { return monthlyFee_; }
    void setMonthlyFee(double f) noexcept { monthlyFee_ = f; }

    RoomStatus status() const noexcept { return status_; }
    void setStatus(RoomStatus s) noexcept { status_ = s; }

    bool isActive() const noexcept { return isActive_; }
    void setActive(bool a) noexcept { isActive_ = a; }

    QString notes() const { return notes_; }
    void setNotes(const QString &v) { notes_ = v.trimmed(); }

    QDateTime createdAt() const { return createdAt_; }
    void setCreatedAt(const QDateTime &dt) { createdAt_ = dt; }

    QDateTime updatedAt() const { return updatedAt_; }
    void setUpdatedAt(const QDateTime &dt) { updatedAt_ = dt; }

    int availableBeds() const noexcept
    {
        return capacity_ > occupiedBeds_ ? capacity_ - occupiedBeds_ : 0;
    }

    bool hasCapacity() const noexcept
    {
        return isActive_ && status_ != RoomStatus::Maintenance && availableBeds() > 0;
    }

    QString displayName() const
    {
        return QStringLiteral("%1 - %2").arg(blockName_, roomNumber_);
    }

    QString validationError() const
    {
        if (roomNumber_.isEmpty()) return QStringLiteral("Room number is required.");
        if (blockName_.isEmpty()) return QStringLiteral("Block name is required.");
        if (capacity_ <= 0) return QStringLiteral("Capacity must be positive.");
        if (occupiedBeds_ < 0 || occupiedBeds_ > capacity_)
            return QStringLiteral("Occupied beds must be between 0 and capacity.");
        if (monthlyFee_ < 0) return QStringLiteral("Monthly fee cannot be negative.");
        return {};
    }

private:
    qint64 id_ = 0;
    QString roomNumber_;
    QString blockName_;
    int floor_ = 0;
    RoomType roomType_ = RoomType::Double;
    int capacity_ = 1;
    int occupiedBeds_ = 0;
    double monthlyFee_ = 0.0;
    RoomStatus status_ = RoomStatus::Available;
    bool isActive_ = true;
    QString notes_;
    QDateTime createdAt_;
    QDateTime updatedAt_;
};
