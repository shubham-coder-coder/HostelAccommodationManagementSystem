#pragma once

#include "database/DatabaseManager.h"
#include "models/AcademicRecord.h"
#include <vector>
#include <optional>

class AcademicRepository {
public:
    explicit AcademicRepository(DatabaseManager &db);

    bool save(const AcademicRecord &record, QString *error = nullptr);
    std::vector<AcademicRecord> listForStudent(qint64 studentId, QString *error = nullptr);
    std::vector<AcademicRecord> listAll(QString *error = nullptr);
    bool remove(qint64 recordId, QString *error = nullptr);

    std::optional<double> calculateGpa(qint64 studentId, int semester, QString *error = nullptr);
    std::optional<double> calculateCgpa(qint64 studentId, QString *error = nullptr);

private:
    DatabaseManager &db_;
};
