#pragma once

#include "database/DatabaseManager.h"
#include "models/Allocation.h"

#include <optional>
#include <vector>
#include <QString>

class AllocationRepository
{
public:
    explicit AllocationRepository(DatabaseManager &db);

    std::optional<Allocation> findById(qint64 allocationId, QString *error = nullptr);
    std::optional<Allocation> findActiveByStudent(qint64 studentId, QString *error = nullptr);
    std::vector<Allocation> listActive(QString *error = nullptr);
    std::vector<Allocation> listByStudent(qint64 studentId, QString *error = nullptr);
    std::vector<Allocation> listByRoom(qint64 roomId, QString *error = nullptr);

    bool insert(Allocation &allocation, QString *error = nullptr);
    bool vacate(qint64 allocationId, const QDate &vacatedDate, QString *error = nullptr);

private:
    Allocation mapRow(sql::ResultSet &rs, bool withJoins = false);
    DatabaseManager &db_;
};
