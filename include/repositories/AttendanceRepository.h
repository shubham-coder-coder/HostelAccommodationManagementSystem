#pragma once

#include "database/DatabaseManager.h"
#include "models/AttendanceRecord.h"

#include <QString>
#include <vector>

class AttendanceRepository final
{
public:
    explicit AttendanceRepository(DatabaseManager &db);

    // Insert a record or update the same student's record for the same date.
    bool save(const AttendanceRecord &record, QString *error = nullptr);
    std::vector<AttendanceRecord> listForDate(const QDate &date,
                                               QString *error = nullptr);
    std::vector<AttendanceRecord> listForStudent(qint64 studentId,
                                                  QString *error = nullptr);

private:
    DatabaseManager &db_;
};
