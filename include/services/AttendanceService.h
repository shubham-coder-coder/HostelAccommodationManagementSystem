#pragma once

#include "database/DatabaseManager.h"
#include "models/AttendanceRecord.h"
#include "repositories/AttendanceRepository.h"

#include <QString>
#include <vector>

class AttendanceService final
{
public:
    explicit AttendanceService(DatabaseManager &db);
    bool record(AttendanceRecord record, QString *error = nullptr);
    std::vector<AttendanceRecord> forDate(const QDate &date, QString *error = nullptr);
    std::vector<AttendanceRecord> forStudent(qint64 studentId, QString *error = nullptr);

private:
    AttendanceRepository repository_;
};
