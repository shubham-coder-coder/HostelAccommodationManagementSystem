#pragma once

#include "database/DatabaseManager.h"
#include "models/LeaveRequest.h"

#include <optional>
#include <vector>
#include <QString>

class LeaveRepository
{
public:
    explicit LeaveRepository(DatabaseManager &db);

    std::optional<LeaveRequest> findById(qint64 leaveId, QString *error = nullptr);
    std::vector<LeaveRequest> listAll(QString *error = nullptr);
    std::vector<LeaveRequest> listByStudent(qint64 studentId, QString *error = nullptr);
    std::vector<LeaveRequest> listPending(QString *error = nullptr);

    bool insert(LeaveRequest &request, QString *error = nullptr);
    bool review(qint64 leaveId, const QString &status, const QString &comment,
                qint64 reviewerUserId, QString *error = nullptr);

private:
    LeaveRequest mapRow(sql::ResultSet &rs);
    DatabaseManager &db_;
};
