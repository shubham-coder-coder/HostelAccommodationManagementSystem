#pragma once

#include "common/Types.h"

#include <QDate>
#include <QDateTime>
#include <QString>
#include <optional>

class LeaveRequest
{
public:
    LeaveRequest() = default;

    qint64 id() const noexcept { return id_; }
    void setId(qint64 id) noexcept { id_ = id; }

    qint64 studentId() const noexcept { return studentId_; }
    void setStudentId(qint64 id) noexcept { studentId_ = id; }

    QDate fromDate() const { return fromDate_; }
    void setFromDate(const QDate &d) { fromDate_ = d; }

    QDate toDate() const { return toDate_; }
    void setToDate(const QDate &d) { toDate_ = d; }

    QString reason() const { return reason_; }
    void setReason(const QString &v) { reason_ = v.trimmed(); }

    QDateTime appliedAt() const { return appliedAt_; }
    void setAppliedAt(const QDateTime &dt) { appliedAt_ = dt; }

    LeaveStatus status() const noexcept { return status_; }
    void setStatus(LeaveStatus s) noexcept { status_ = s; }

    QString approvalComment() const { return approvalComment_; }
    void setApprovalComment(const QString &v) { approvalComment_ = v.trimmed(); }

    std::optional<qint64> reviewedByUserId() const { return reviewedByUserId_; }
    void setReviewedByUserId(const std::optional<qint64> &id) { reviewedByUserId_ = id; }

    std::optional<QDateTime> reviewedAt() const { return reviewedAt_; }
    void setReviewedAt(const std::optional<QDateTime> &dt) { reviewedAt_ = dt; }

    QDateTime createdAt() const { return createdAt_; }
    void setCreatedAt(const QDateTime &dt) { createdAt_ = dt; }

    QString studentName() const { return studentName_; }
    void setStudentName(const QString &v) { studentName_ = v; }

    QString studentUsn() const { return studentUsn_; }
    void setStudentUsn(const QString &v) { studentUsn_ = v; }

    QString validationError() const
    {
        if (!fromDate_.isValid() || !toDate_.isValid())
            return QStringLiteral("From and to dates are required.");
        if (toDate_ < fromDate_)
            return QStringLiteral("To date must be on or after from date.");
        if (reason_.isEmpty())
            return QStringLiteral("Reason is required.");
        return {};
    }

private:
    qint64 id_ = 0;
    qint64 studentId_ = 0;
    QDate fromDate_;
    QDate toDate_;
    QString reason_;
    QDateTime appliedAt_;
    LeaveStatus status_ = LeaveStatus::Pending;
    QString approvalComment_;
    std::optional<qint64> reviewedByUserId_;
    std::optional<QDateTime> reviewedAt_;
    QDateTime createdAt_;
    QString studentName_;
    QString studentUsn_;
};
