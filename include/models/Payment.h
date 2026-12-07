#pragma once

#include "common/Types.h"

#include <QDateTime>
#include <QString>
#include <optional>

class Payment
{
public:
    Payment() = default;

    qint64 id() const noexcept { return id_; }
    void setId(qint64 id) noexcept { id_ = id; }

    qint64 studentId() const noexcept { return studentId_; }
    void setStudentId(qint64 id) noexcept { studentId_ = id; }

    double amount() const noexcept { return amount_; }
    void setAmount(double a) noexcept { amount_ = a; }

    QDateTime paymentDate() const { return paymentDate_; }
    void setPaymentDate(const QDateTime &dt) { paymentDate_ = dt; }

    PaymentMethod paymentMethod() const noexcept { return paymentMethod_; }
    void setPaymentMethod(PaymentMethod m) noexcept { paymentMethod_ = m; }

    QString transactionReference() const { return transactionReference_; }
    void setTransactionReference(const QString &v) { transactionReference_ = v.trimmed(); }

    QString paymentType() const { return paymentType_; }
    void setPaymentType(const QString &v) { paymentType_ = v.trimmed(); }

    PaymentStatus status() const noexcept { return status_; }
    void setStatus(PaymentStatus s) noexcept { status_ = s; }

    QString notes() const { return notes_; }
    void setNotes(const QString &v) { notes_ = v.trimmed(); }

    std::optional<qint64> recordedByUserId() const { return recordedByUserId_; }
    void setRecordedByUserId(const std::optional<qint64> &id) { recordedByUserId_ = id; }

    QDateTime createdAt() const { return createdAt_; }
    void setCreatedAt(const QDateTime &dt) { createdAt_ = dt; }

    QString studentName() const { return studentName_; }
    void setStudentName(const QString &v) { studentName_ = v; }

    QString studentUsn() const { return studentUsn_; }
    void setStudentUsn(const QString &v) { studentUsn_ = v; }

private:
    qint64 id_ = 0;
    qint64 studentId_ = 0;
    double amount_ = 0.0;
    QDateTime paymentDate_;
    PaymentMethod paymentMethod_ = PaymentMethod::Cash;
    QString transactionReference_;
    QString paymentType_;
    PaymentStatus status_ = PaymentStatus::Completed;
    QString notes_;
    std::optional<qint64> recordedByUserId_;
    QDateTime createdAt_;
    QString studentName_;
    QString studentUsn_;
};
