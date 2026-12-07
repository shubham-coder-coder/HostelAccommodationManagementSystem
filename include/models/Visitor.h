#pragma once

#include "common/Types.h"

#include <QDateTime>
#include <QString>
#include <optional>

class Visitor
{
public:
    Visitor() = default;

    qint64 id() const noexcept { return id_; }
    void setId(qint64 id) noexcept { id_ = id; }

    QString visitorName() const { return visitorName_; }
    void setVisitorName(const QString &v) { visitorName_ = v.trimmed(); }

    QString phone() const { return phone_; }
    void setPhone(const QString &v) { phone_ = v.trimmed(); }

    QString email() const { return email_; }
    void setEmail(const QString &v) { email_ = v.trimmed(); }

    QDateTime createdAt() const { return createdAt_; }
    void setCreatedAt(const QDateTime &dt) { createdAt_ = dt; }

private:
    qint64 id_ = 0;
    QString visitorName_;
    QString phone_;
    QString email_;
    QDateTime createdAt_;
};

class VisitorEntry
{
public:
    VisitorEntry() = default;

    qint64 id() const noexcept { return id_; }
    void setId(qint64 id) noexcept { id_ = id; }

    qint64 visitorId() const noexcept { return visitorId_; }
    void setVisitorId(qint64 id) noexcept { visitorId_ = id; }

    qint64 studentId() const noexcept { return studentId_; }
    void setStudentId(qint64 id) noexcept { studentId_ = id; }

    QString relationshipToStudent() const { return relationshipToStudent_; }
    void setRelationshipToStudent(const QString &v) { relationshipToStudent_ = v.trimmed(); }

    QString purpose() const { return purpose_; }
    void setPurpose(const QString &v) { purpose_ = v.trimmed(); }

    QDateTime entryTime() const { return entryTime_; }
    void setEntryTime(const QDateTime &dt) { entryTime_ = dt; }

    std::optional<QDateTime> exitTime() const { return exitTime_; }
    void setExitTime(const std::optional<QDateTime> &dt) { exitTime_ = dt; }

    VisitorEntryStatus status() const noexcept { return status_; }
    void setStatus(VisitorEntryStatus s) noexcept { status_ = s; }

    std::optional<qint64> recordedByUserId() const { return recordedByUserId_; }
    void setRecordedByUserId(const std::optional<qint64> &id) { recordedByUserId_ = id; }

    QString notes() const { return notes_; }
    void setNotes(const QString &v) { notes_ = v.trimmed(); }

    // Display helpers
    QString visitorName() const { return visitorName_; }
    void setVisitorName(const QString &v) { visitorName_ = v; }

    QString visitorPhone() const { return visitorPhone_; }
    void setVisitorPhone(const QString &v) { visitorPhone_ = v; }

    QString studentName() const { return studentName_; }
    void setStudentName(const QString &v) { studentName_ = v; }

    QString studentUsn() const { return studentUsn_; }
    void setStudentUsn(const QString &v) { studentUsn_ = v; }

private:
    qint64 id_ = 0;
    qint64 visitorId_ = 0;
    qint64 studentId_ = 0;
    QString relationshipToStudent_;
    QString purpose_;
    QDateTime entryTime_;
    std::optional<QDateTime> exitTime_;
    VisitorEntryStatus status_ = VisitorEntryStatus::Inside;
    std::optional<qint64> recordedByUserId_;
    QString notes_;
    QString visitorName_;
    QString visitorPhone_;
    QString studentName_;
    QString studentUsn_;
};
