#pragma once

#include "database/DatabaseManager.h"
#include "models/Payment.h"
#include "repositories/PaymentRepository.h"
#include "repositories/StudentRepository.h"

#include <optional>
#include <vector>
#include <QString>
#include <QDate>

class PaymentService
{
public:
    explicit PaymentService(DatabaseManager &db);

    bool recordPayment(qint64 studentId, double amount, const QString &method,
                       const QString &paymentType, const QString &txnRef,
                       const QString &notes, QString *error = nullptr);

    std::vector<Payment> listAll(QString *error = nullptr);
    std::vector<Payment> listByStudent(qint64 studentId, QString *error = nullptr);
    double totalPaidByStudent(qint64 studentId, QString *error = nullptr);

private:
    DatabaseManager &db_;
    PaymentRepository paymentRepo_;
    StudentRepository studentRepo_;
};
