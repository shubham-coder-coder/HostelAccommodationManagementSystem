#pragma once

#include "database/DatabaseManager.h"
#include "models/Payment.h"

#include <optional>
#include <vector>
#include <QString>
#include <QDate>

class PaymentRepository
{
public:
    explicit PaymentRepository(DatabaseManager &db);

    std::optional<Payment> findById(qint64 paymentId, QString *error = nullptr);
    std::vector<Payment> listByStudent(qint64 studentId, QString *error = nullptr);
    std::vector<Payment> listAll(QString *error = nullptr);
    std::vector<Payment> listBetween(const QDate &from, const QDate &to, QString *error = nullptr);

    bool insert(Payment &payment, QString *error = nullptr);

    // Sum of completed payments for a student.
    double totalPaidByStudent(qint64 studentId, QString *error = nullptr);

private:
    Payment mapRow(sql::ResultSet &rs);
    DatabaseManager &db_;
};
