#pragma once

#include "database/DatabaseManager.h"
#include "models/Student.h"

#include <optional>
#include <vector>
#include <QString>

class StudentRepository
{
public:
    explicit StudentRepository(DatabaseManager &db);

    std::optional<Student> findById(qint64 studentId, QString *error = nullptr);
    std::optional<Student> findByUsn(const QString &usn, QString *error = nullptr);
    std::optional<Student> findByUserId(qint64 userId, QString *error = nullptr);
    std::vector<Student> listAll(bool activeOnly = false, QString *error = nullptr);
    std::vector<Student> search(const QString &query, QString *error = nullptr);

    bool insert(Student &student, QString *error = nullptr);
    bool update(const Student &student, QString *error = nullptr);
    bool setStatus(qint64 studentId, StudentStatus status, QString *error = nullptr);

private:
    Student mapRow(sql::ResultSet &rs);
    DatabaseManager &db_;
};
