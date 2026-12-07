#pragma once

#include "common/Types.h"

#include <QDate>
#include <QDateTime>
#include <QString>
#include <optional>

class FeeCharge
{
public:
    FeeCharge() = default;

    qint64 id() const noexcept { return id_; }
    void setId(qint64 id) noexcept { id_ = id; }

    qint64 studentId() const noexcept { return studentId_; }
    void setStudentId(qint64 id) noexcept { studentId_ = id; }

    FeeType feeType() const noexcept { return feeType_; }
    void setFeeType(FeeType t) noexcept { feeType_ = t; }

    QString description() const { return description_; }
    void setDescription(const QString &v) { description_ = v.trimmed(); }

    double amount() const noexcept { return amount_; }
    void setAmount(double a) noexcept { amount_ = a; }

    double amountPaid() const noexcept { return amountPaid_; }
    void setAmountPaid(double a) noexcept { amountPaid_ = a; }

    QDate dueDate() const { return dueDate_; }
    void setDueDate(const QDate &d) { dueDate_ = d; }

    QDate chargeDate() const { return chargeDate_; }
    void setChargeDate(const QDate &d) { chargeDate_ = d; }

    ChargeStatus status() const noexcept { return status_; }
    void setStatus(ChargeStatus s) noexcept { status_ = s; }

    std::optional<qint64> createdByUserId() const { return createdByUserId_; }
    void setCreatedByUserId(const std::optional<qint64> &id) { createdByUserId_ = id; }

    QDateTime createdAt() const { return createdAt_; }
    void setCreatedAt(const QDateTime &dt) { createdAt_ = dt; }

    QString studentName() const { return studentName_; }
    void setStudentName(const QString &v) { studentName_ = v; }

    QString studentUsn() const { return studentUsn_; }
    void setStudentUsn(const QString &v) { studentUsn_ = v; }

    double remaining() const noexcept
    {
        const double rem = amount_ - amountPaid_;
        return rem > 0.0 ? rem : 0.0;
    }

    bool isOpen() const noexcept
    {
        return status_ == ChargeStatus::Open || status_ == ChargeStatus::PartiallyPaid;
    }

private:
    qint64 id_ = 0;
    qint64 studentId_ = 0;
    FeeType feeType_ = FeeType::HostelFee;
    QString description_;
    double amount_ = 0.0;
    double amountPaid_ = 0.0; // computed from payment_allocations when loaded
    QDate dueDate_;
    QDate chargeDate_;
    ChargeStatus status_ = ChargeStatus::Open;
    std::optional<qint64> createdByUserId_;
    QDateTime createdAt_;
    QString studentName_;
    QString studentUsn_;
};
