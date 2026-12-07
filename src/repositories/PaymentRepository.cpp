#include "repositories/PaymentRepository.h"
#include "common/Types.h"

#include <memory>

namespace {
QString sqlError(const sql::SQLException &ex)
{
    (void)ex;
    return QStringLiteral("Database operation failed. Please try again or contact an administrator.");
}
}

PaymentRepository::PaymentRepository(DatabaseManager &db) : db_(db) {}

Payment PaymentRepository::mapRow(sql::ResultSet &rs)
{
    Payment p;
    p.setId(rs.getInt64("payment_id"));
    p.setStudentId(rs.getInt64("student_id"));
    p.setAmount(rs.getDouble("amount"));
    p.setPaymentDate(QDateTime::fromString(
        QString::fromStdString(rs.getString("payment_date")), Qt::ISODate));
    if (auto m = paymentMethodFromString(QString::fromStdString(rs.getString("payment_method"))))
        p.setPaymentMethod(*m);
    if (!rs.isNull("transaction_reference"))
        p.setTransactionReference(QString::fromStdString(rs.getString("transaction_reference")));
    p.setPaymentType(QString::fromStdString(rs.getString("payment_type")));
    if (auto s = paymentStatusFromString(QString::fromStdString(rs.getString("status"))))
        p.setStatus(*s);
    if (!rs.isNull("notes"))
        p.setNotes(QString::fromStdString(rs.getString("notes")));
    try {
        if (!rs.isNull("full_name"))
            p.setStudentName(QString::fromStdString(rs.getString("full_name")));
        if (!rs.isNull("usn"))
            p.setStudentUsn(QString::fromStdString(rs.getString("usn")));
    } catch (...) {
    }
    return p;
}

std::optional<Payment> PaymentRepository::findById(qint64 paymentId, QString *error)
{
    try {
        std::unique_ptr<sql::PreparedStatement> st(db_.connection().prepareStatement(
            "SELECT p.*, s.full_name, s.usn FROM payments p "
            "JOIN active_students s ON s.student_id = p.student_id WHERE p.payment_id = ?"));
        st->setInt64(1, paymentId);
        std::unique_ptr<sql::ResultSet> rs(st->executeQuery());
        if (rs->next()) return mapRow(*rs);
        if (error) *error = QStringLiteral("Payment not found.");
        return std::nullopt;
    } catch (const sql::SQLException &ex) {
        if (error) *error = sqlError(ex);
        return std::nullopt;
    }
}

std::vector<Payment> PaymentRepository::listByStudent(qint64 studentId, QString *error)
{
    std::vector<Payment> out;
    try {
        std::unique_ptr<sql::PreparedStatement> st(db_.connection().prepareStatement(
            "SELECT p.*, s.full_name, s.usn FROM payments p "
            "JOIN active_students s ON s.student_id = p.student_id "
            "WHERE p.student_id = ? ORDER BY p.payment_date DESC"));
        st->setInt64(1, studentId);
        std::unique_ptr<sql::ResultSet> rs(st->executeQuery());
        while (rs->next()) out.push_back(mapRow(*rs));
    } catch (const sql::SQLException &ex) {
        if (error) *error = sqlError(ex);
    }
    return out;
}

std::vector<Payment> PaymentRepository::listAll(QString *error)
{
    std::vector<Payment> out;
    try {
        std::unique_ptr<sql::Statement> st(db_.connection().createStatement());
        std::unique_ptr<sql::ResultSet> rs(st->executeQuery(
            "SELECT p.*, s.full_name, s.usn FROM payments p "
            "JOIN active_students s ON s.student_id = p.student_id "
            "ORDER BY p.payment_date DESC LIMIT 500"));
        while (rs->next()) out.push_back(mapRow(*rs));
    } catch (const sql::SQLException &ex) {
        if (error) *error = sqlError(ex);
    }
    return out;
}

std::vector<Payment> PaymentRepository::listBetween(const QDate &from, const QDate &to, QString *error)
{
    std::vector<Payment> out;
    try {
        std::unique_ptr<sql::PreparedStatement> st(db_.connection().prepareStatement(
            "SELECT p.*, s.full_name, s.usn FROM payments p "
            "JOIN active_students s ON s.student_id = p.student_id "
            "WHERE DATE(p.payment_date) BETWEEN ? AND ? ORDER BY p.payment_date DESC"));
        st->setString(1, from.toString(Qt::ISODate).toStdString());
        st->setString(2, to.toString(Qt::ISODate).toStdString());
        std::unique_ptr<sql::ResultSet> rs(st->executeQuery());
        while (rs->next()) out.push_back(mapRow(*rs));
    } catch (const sql::SQLException &ex) {
        if (error) *error = sqlError(ex);
    }
    return out;
}

bool PaymentRepository::insert(Payment &payment, QString *error)
{
    try {
        std::unique_ptr<sql::PreparedStatement> st(db_.connection().prepareStatement(
            "INSERT INTO payments (student_id, amount, payment_date, payment_method, "
            "transaction_reference, payment_type, status, notes, recorded_by_user_id) "
            "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)"));
        st->setInt64(1, payment.studentId());
        st->setDouble(2, payment.amount());
        st->setString(3, payment.paymentDate().toString(Qt::ISODate).toStdString());
        st->setString(4, paymentMethodToString(payment.paymentMethod()).toStdString());
        if (payment.transactionReference().isEmpty())
            st->setNull(5, sql::DataType::VARCHAR);
        else
            st->setString(5, payment.transactionReference().toStdString());
        st->setString(6, payment.paymentType().toStdString());
        st->setString(7, paymentStatusToString(payment.status()).toStdString());
        if (payment.notes().isEmpty())
            st->setNull(8, sql::DataType::VARCHAR);
        else
            st->setString(8, payment.notes().toStdString());
        if (payment.recordedByUserId())
            st->setInt64(9, *payment.recordedByUserId());
        else
            st->setNull(9, sql::DataType::BIGINT);
        st->executeUpdate();

        std::unique_ptr<sql::Statement> idSt(db_.connection().createStatement());
        std::unique_ptr<sql::ResultSet> idRs(idSt->executeQuery("SELECT LAST_INSERT_ID()"));
        if (idRs->next()) payment.setId(idRs->getInt64(1));
        return true;
    } catch (const sql::SQLException &ex) {
        if (error) *error = sqlError(ex);
        return false;
    }
}

double PaymentRepository::totalPaidByStudent(qint64 studentId, QString *error)
{
    try {
        std::unique_ptr<sql::PreparedStatement> st(db_.connection().prepareStatement(
            "SELECT COALESCE(SUM(amount), 0) AS total FROM payments "
            "WHERE student_id = ? AND status = 'COMPLETED'"));
        st->setInt64(1, studentId);
        std::unique_ptr<sql::ResultSet> rs(st->executeQuery());
        if (rs->next()) return rs->getDouble("total");
    } catch (const sql::SQLException &ex) {
        if (error) *error = sqlError(ex);
    }
    return 0.0;
}
