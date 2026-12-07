#pragma once

#include "database/DatabaseManager.h"
#include "models/Allocation.h"
#include "repositories/AllocationRepository.h"
#include "repositories/RoomRepository.h"
#include "repositories/StudentRepository.h"

#include <optional>
#include <QString>
#include <QDate>

class AllocationService
{
public:
    explicit AllocationService(DatabaseManager &db);

    // Allocate a student to a room inside a transaction.
    // Enforces: student active, no existing active allocation, room has capacity & not maintenance.
    bool allocateRoom(qint64 studentId, qint64 roomId, const QDate &date,
                      const QString &notes, QString *errorMessage = nullptr);

    // Vacate the student's current active allocation.
    bool vacateRoom(qint64 studentId, const QDate &vacatedDate, QString *errorMessage = nullptr);

    // Transfer: vacate current + allocate to new room in one transaction.
    bool transferRoom(qint64 studentId, qint64 newRoomId, const QDate &date,
                      const QString &remarks, QString *errorMessage = nullptr);

    std::vector<Allocation> listActiveAllocations(QString *error = nullptr);
    std::optional<Allocation> currentAllocationForStudent(qint64 studentId, QString *error = nullptr);

private:
    DatabaseManager &db_;
    AllocationRepository allocationRepo_;
    RoomRepository roomRepo_;
    StudentRepository studentRepo_;
};
