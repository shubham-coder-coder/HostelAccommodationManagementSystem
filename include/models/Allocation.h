#pragma once

#include "common/Types.h"

#include <QDate>
#include <QDateTime>
#include <QString>
#include <optional>

class Allocation
{
public:
    Allocation() = default;

    qint64 id() const noexcept { return id_; }
    void setId(qint64 id) noexcept { id_ = id; }

    qint64 studentId() const noexcept { return studentId_; }
    void setStudentId(qint64 id) noexcept { studentId_ = id; }

    qint64 roomId() const noexcept { return roomId_; }
    void setRoomId(qint64 id) noexcept { roomId_ = id; }

    QDate allocationDate() const { return allocationDate_; }
    void setAllocationDate(const QDate &d) { allocationDate_ = d; }

    std::optional<QDate> vacatedDate() const { return vacatedDate_; }
    void setVacatedDate(const std::optional<QDate> &d) { vacatedDate_ = d; }

    AllocationStatus status() const noexcept { return status_; }
    void setStatus(AllocationStatus s) noexcept { status_ = s; }

    std::optional<qint64> allocatedByUserId() const { return allocatedByUserId_; }
    void setAllocatedByUserId(const std::optional<qint64> &id) { allocatedByUserId_ = id; }

    QString notes() const { return notes_; }
    void setNotes(const QString &v) { notes_ = v.trimmed(); }

    QDateTime createdAt() const { return createdAt_; }
    void setCreatedAt(const QDateTime &dt) { createdAt_ = dt; }

    // Convenience display fields (filled by joins, not persisted on the model itself)
    QString studentName() const { return studentName_; }
    void setStudentName(const QString &v) { studentName_ = v; }

    QString studentUsn() const { return studentUsn_; }
    void setStudentUsn(const QString &v) { studentUsn_ = v; }

    QString roomDisplay() const { return roomDisplay_; }
    void setRoomDisplay(const QString &v) { roomDisplay_ = v; }

    bool isActive() const noexcept { return status_ == AllocationStatus::Active; }

private:
    qint64 id_ = 0;
    qint64 studentId_ = 0;
    qint64 roomId_ = 0;
    QDate allocationDate_;
    std::optional<QDate> vacatedDate_;
    AllocationStatus status_ = AllocationStatus::Active;
    std::optional<qint64> allocatedByUserId_;
    QString notes_;
    QDateTime createdAt_;
    QString studentName_;
    QString studentUsn_;
    QString roomDisplay_;
};
