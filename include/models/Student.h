#pragma once
#include "common/PersonValidation.h"

#include "common/Types.h"
#include "academic/StudyYear.h"

#include <QDate>
#include <QDateTime>
#include <QString>
#include <optional>

class Student
{
public:
    Student() = default;

    qint64 id() const noexcept { return id_; }
    void setId(qint64 id) noexcept { id_ = id; }

    std::optional<qint64> userId() const { return userId_; }
    void setUserId(const std::optional<qint64> &id) { userId_ = id; }

    QString fullName() const { return fullName_; }
    void setFullName(const QString &v) { fullName_ = v.trimmed(); }

    QString usn() const { return usn_; }
    void setUsn(const QString &v) { usn_ = v.trimmed().toUpper(); }

    Gender gender() const noexcept { return gender_; }
    void setGender(Gender g) noexcept { gender_ = g; }

    std::optional<QDate> dateOfBirth() const { return dateOfBirth_; }
    void setDateOfBirth(const std::optional<QDate> &d) { dateOfBirth_ = d; }

    QString phone() const { return phone_; }
    void setPhone(const QString &v) { phone_ = v.trimmed(); }

    QString email() const { return email_; }
    void setEmail(const QString &v) { email_ = v.trimmed(); }

    QString address() const { return address_; }
    void setAddress(const QString &v) { address_ = v.trimmed(); }

    QString department() const { return department_; }
    void setDepartment(const QString &v) { department_ = v.trimmed(); }

    std::optional<int> semester() const { return semester_; }
    void setSemester(const std::optional<int> &s) { semester_ = s; }

    std::optional<int> academicYear() const
    {
        const int year = StudyYear::fromSemester(semester_.value_or(0));
        if (year == 0) return std::nullopt;
        return year;
    }

    QString guardianName() const { return guardianName_; }
    void setGuardianName(const QString &v) { guardianName_ = v.trimmed(); }

    QString guardianPhone() const { return guardianPhone_; }
    void setGuardianPhone(const QString &v) { guardianPhone_ = v.trimmed(); }

    QDate admissionDate() const { return admissionDate_; }
    void setAdmissionDate(const QDate &d) { admissionDate_ = d; }

    StudentStatus status() const noexcept { return status_; }
    void setStatus(StudentStatus s) noexcept { status_ = s; }

    QDateTime createdAt() const { return createdAt_; }
    void setCreatedAt(const QDateTime &dt) { createdAt_ = dt; }

    QDateTime updatedAt() const { return updatedAt_; }
    void setUpdatedAt(const QDateTime &dt) { updatedAt_ = dt; }

    bool isActiveStudent() const noexcept { return status_ == StudentStatus::Active; }

    QString validationError() const
    {
        const QString problem = PersonValidation::student(fullName_, usn_, phone_, email_, department_, guardianName_, guardianPhone_);
        if (!problem.isEmpty()) return problem;
        if (!academicYear()) return QStringLiteral("Please enter a semester from 1 to 8.");
        if (!admissionDate_.isValid()) return QStringLiteral("Admission date is required.");
        return {};
    }

private:
    qint64 id_ = 0;
    std::optional<qint64> userId_;
    QString fullName_;
    QString usn_;
    Gender gender_ = Gender::PreferNotToSay;
    std::optional<QDate> dateOfBirth_;
    QString phone_;
    QString email_;
    QString address_;
    QString department_;
    std::optional<int> semester_;
    QString guardianName_;
    QString guardianPhone_;
    QDate admissionDate_;
    StudentStatus status_ = StudentStatus::Active;
    QDateTime createdAt_;
    QDateTime updatedAt_;
};
