#pragma once

#include "database/DatabaseManager.h"
#include "repositories/AcademicRepository.h"
#include <memory>

class AcademicService {
public:
    explicit AcademicService(DatabaseManager &db);

    bool recordGrade(const AcademicRecord &record, QString *error = nullptr);
    std::vector<AcademicRecord> getRecordsForStudent(qint64 studentId, QString *error = nullptr);
    std::vector<AcademicRecord> getAllRecords(QString *error = nullptr);
    bool deleteGrade(qint64 recordId, QString *error = nullptr);

    std::optional<double> calculateSemesterGpa(qint64 studentId, int semester, QString *error = nullptr);
    std::optional<double> calculateCumulativeGpa(qint64 studentId, QString *error = nullptr);

private:
    DatabaseManager &db_;
    std::unique_ptr<AcademicRepository> repo_;
};
