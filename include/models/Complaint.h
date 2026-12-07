#pragma once

#include "common/Types.h"

#include <QDateTime>
#include <QString>
#include <optional>

class Complaint
{
public:
    Complaint() = default;

    qint64 id() const noexcept { return id_; }
    void setId(qint64 id) noexcept { id_ = id; }

    qint64 studentId() const noexcept { return studentId_; }
    void setStudentId(qint64 id) noexcept { studentId_ = id; }

    std::optional<qint64> roomId() const { return roomId_; }
    void setRoomId(const std::optional<qint64> &id) { roomId_ = id; }

    ComplaintCategory category() const noexcept { return category_; }
    void setCategory(ComplaintCategory c) noexcept { category_ = c; }

    QString description() const { return description_; }
    void setDescription(const QString &v) { description_ = v.trimmed(); }

    QDateTime complaintDate() const { return complaintDate_; }
    void setComplaintDate(const QDateTime &dt) { complaintDate_ = dt; }

    ComplaintPriority priority() const noexcept { return priority_; }
    void setPriority(ComplaintPriority p) noexcept { priority_ = p; }

    ComplaintStatus status() const noexcept { return status_; }
    void setStatus(ComplaintStatus s) noexcept { status_ = s; }

    QString resolutionComment() const { return resolutionComment_; }
    void setResolutionComment(const QString &v) { resolutionComment_ = v.trimmed(); }

    std::optional<qint64> assignedToUserId() const { return assignedToUserId_; }
    void setAssignedToUserId(const std::optional<qint64> &id) { assignedToUserId_ = id; }

    std::optional<QDateTime> resolvedAt() const { return resolvedAt_; }
    void setResolvedAt(const std::optional<QDateTime> &dt) { resolvedAt_ = dt; }

    QDateTime updatedAt() const { return updatedAt_; }
    void setUpdatedAt(const QDateTime &dt) { updatedAt_ = dt; }

    QString studentName() const { return studentName_; }
    void setStudentName(const QString &v) { studentName_ = v; }

    QString studentUsn() const { return studentUsn_; }
    void setStudentUsn(const QString &v) { studentUsn_ = v; }

    QString roomDisplay() const { return roomDisplay_; }
    void setRoomDisplay(const QString &v) { roomDisplay_ = v; }

private:
    qint64 id_ = 0;
    qint64 studentId_ = 0;
    std::optional<qint64> roomId_;
    ComplaintCategory category_ = ComplaintCategory::Other;
    QString description_;
    QDateTime complaintDate_;
    ComplaintPriority priority_ = ComplaintPriority::Medium;
    ComplaintStatus status_ = ComplaintStatus::Submitted;
    QString resolutionComment_;
    std::optional<qint64> assignedToUserId_;
    std::optional<QDateTime> resolvedAt_;
    QDateTime updatedAt_;
    QString studentName_;
    QString studentUsn_;
    QString roomDisplay_;
};
