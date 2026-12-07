#include "services/PaymentService.h"
#include "common/Session.h"
#include "common/Types.h"
#include "services/StudentService.h"

PaymentService::PaymentService(DatabaseManager &db)
    : db_(db), paymentRepo_(db), studentRepo_(db) {}

bool PaymentService::recordPayment(qint64 studentId, double amount, const QString &method,
                                   const QString &paymentType, const QString &txnRef,
                                   const QString &notes, QString *error)
{
    if (!Session::instance().canRecordPayments()) {
        if (error) *error = QStringLiteral("You are not authorised to record payments.");
        return false;
    }
    if (amount <= 0) {
        if (error) *error = QStringLiteral("Payment amount must be positive.");
        return false;
    }
    auto methodOpt = paymentMethodFromString(method);
    if (!methodOpt) {
        if (error) *error = QStringLiteral("Invalid payment method.");
        return false;
    }
    QString err;
    auto student = studentRepo_.findById(studentId, &err);
    if (!student) {
        if (error) *error = err.isEmpty() ? QStringLiteral("Student not found.") : err;
        return false;
    }

    Payment p;
    p.setStudentId(studentId);
    p.setAmount(amount);
    p.setPaymentDate(QDateTime::currentDateTime());
    p.setPaymentMethod(*methodOpt);
    p.setPaymentType(paymentType.isEmpty() ? QStringLiteral("HOSTEL_FEE") : paymentType);
    p.setTransactionReference(txnRef);
    p.setNotes(notes);
    p.setStatus(PaymentStatus::Completed);
    p.setRecordedByUserId(Session::instance().userId());
    return paymentRepo_.insert(p, error);
}

std::vector<Payment> PaymentService::listAll(QString *error)
{
    if (!Session::instance().canRecordPayments()) {
        if (error) *error = QStringLiteral("Not authorised to view all payments.");
        return {};
    }
    return paymentRepo_.listAll(error);
}

std::vector<Payment> PaymentService::listByStudent(qint64 studentId, QString *error)
{
    const Session &session = Session::instance();
    if (!session.isAuthenticated()) {
        if (error) *error = QStringLiteral("Authentication required.");
        return {};
    }
    if (session.isStudent()) {
        const auto ownStudent = StudentService(db_).getByUserId(session.userId(), error);
        if (!ownStudent || ownStudent->id() != studentId) {
            if (error && error->isEmpty()) *error = QStringLiteral("Students may view only their own payments.");
            return {};
        }
    }
    if (!session.isStudent() && !session.canRecordPayments()) {
        if (error) *error = QStringLiteral("Not authorised.");
        return {};
    }
    return paymentRepo_.listByStudent(studentId, error);
}

double PaymentService::totalPaidByStudent(qint64 studentId, QString *error)
{
    const Session &session = Session::instance();
    if (!session.isAuthenticated() || (!session.isStudent() && !session.canRecordPayments())) {
        if (error) *error = QStringLiteral("Not authorised to view this payment total.");
        return 0.0;
    }
    if (session.isStudent()) {
        const auto ownStudent = StudentService(db_).getByUserId(session.userId(), error);
        if (!ownStudent || ownStudent->id() != studentId) {
            if (error && error->isEmpty()) *error = QStringLiteral("Students may view only their own payment total.");
            return 0.0;
        }
    }
    return paymentRepo_.totalPaidByStudent(studentId, error);
}
