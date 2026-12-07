#pragma once

#include "database/DatabaseManager.h"
#include "models/Student.h"
#include "repositories/StudentRepository.h"

#include <optional>
#include <vector>
#include <QString>

class StudentService
{
public:
    explicit StudentService(DatabaseManager &db);

    std::vector<Student> listStudents(bool activeOnly = false, QString *error = nullptr);
    std::vector<Student> searchStudents(const QString &query, QString *error = nullptr);
    std::optional<Student> getById(qint64 id, QString *error = nullptr);
    std::optional<Student> getByUserId(qint64 userId, QString *error = nullptr);

    bool createStudent(Student &student, QString *error = nullptr);
    bool updateStudent(const Student &student, QString *error = nullptr);
    bool deactivateStudent(qint64 studentId, QString *error = nullptr);

private:
    DatabaseManager &db_;
    StudentRepository repo_;
};
