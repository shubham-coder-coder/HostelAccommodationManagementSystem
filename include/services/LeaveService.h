#pragma once

#include "database/DatabaseManager.h"
#include "models/LeaveRequest.h"
#include "repositories/LeaveRepository.h"

#include <vector>
#include <QString>
#include <QDate>

class LeaveService
{
public:
    explicit LeaveService(DatabaseManager &db);

    bool submitRequest(qint64 studentId, const QDate &from, const QDate &to,
                       const QString &reason, QString *error = nullptr);

    bool approve(qint64 leaveId, const QString &comment, QString *error = nullptr);
    bool reject(qint64 leaveId, const QString &comment, QString *error = nullptr);

    std::vector<LeaveRequest> listAll(QString *error = nullptr);
    std::vector<LeaveRequest> listPending(QString *error = nullptr);
    std::vector<LeaveRequest> listByStudent(qint64 studentId, QString *error = nullptr);

private:
    DatabaseManager &db_;
    LeaveRepository leaveRepo_;
};
