#include "services/EmailService.h"
#include <QTcpSocket>
#include <QSslSocket>
#include <QByteArray>
#include <QDateTime>
#include <stdexcept>

EmailService::EmailService(DatabaseManager &db) : db_(db) {}

bool EmailService::loadConfig(SmtpConfig *config, QString *error)
{
    if (!config) return false;
    try {
        if (!db_.isConnected() && !db_.connect(error)) return false;
        std::unique_ptr<sql::PreparedStatement> stmt(db_.connection().prepareStatement(
            "SELECT smtp_host, smtp_port, smtp_username, smtp_password, from_email, from_name, use_tls, use_ssl "
            "FROM smtp_settings ORDER BY setting_id DESC LIMIT 1"));
        std::unique_ptr<sql::ResultSet> rs(stmt->executeQuery());
        if (rs->next()) {
            config->host = QString::fromStdString(rs->getString("smtp_host"));
            config->port = rs->getInt("smtp_port");
            config->username = QString::fromStdString(rs->getString("smtp_username"));
            config->password = QString::fromStdString(rs->getString("smtp_password"));
            config->fromEmail = QString::fromStdString(rs->getString("from_email"));
            config->fromName = QString::fromStdString(rs->getString("from_name"));
            config->useTls = rs->getBoolean("use_tls");
            config->useSsl = rs->getBoolean("use_ssl");
            return true;
        }
        return true; // Use defaults if no row configured yet
    } catch (const sql::SQLException &e) {
        if (error) *error = QString::fromUtf8(e.what());
        return false;
    }
}

bool EmailService::saveConfig(const SmtpConfig &config, QString *error)
{
    try {
        if (!db_.isConnected() && !db_.connect(error)) return false;
        std::unique_ptr<sql::PreparedStatement> stmt(db_.connection().prepareStatement(
            "INSERT INTO smtp_settings (smtp_host, smtp_port, smtp_username, smtp_password, from_email, from_name, use_tls, use_ssl) "
            "VALUES (?, ?, ?, ?, ?, ?, ?, ?)"));
        stmt->setString(1, config.host.trimmed().toUtf8().toStdString());
        stmt->setInt(2, config.port);
        stmt->setString(3, config.username.trimmed().toUtf8().toStdString());
        stmt->setString(4, config.password.toUtf8().toStdString());
        stmt->setString(5, config.fromEmail.trimmed().toUtf8().toStdString());
        stmt->setString(6, config.fromName.trimmed().toUtf8().toStdString());
        stmt->setBoolean(7, config.useTls);
        stmt->setBoolean(8, config.useSsl);
        stmt->executeUpdate();
        return true;
    } catch (const sql::SQLException &e) {
        if (error) *error = QString::fromUtf8(e.what());
        return false;
    }
}

bool EmailService::sendEmail(const SmtpConfig &config,
                             const QString &toEmail,
                             const QString &toName,
                             const QString &subject,
                             const QString &bodyText,
                             const QString &eventType,
                             QString *error)
{
    if (toEmail.trimmed().isEmpty() || !toEmail.contains('@')) {
        if (error) *error = "Recipient email address is invalid or empty.";
        logNotification(toEmail, toName, subject, bodyText, eventType, false, "Invalid email address");
        return false;
    }
    if (config.host.trimmed().isEmpty()) {
        if (error) *error = "SMTP host is not configured.";
        logNotification(toEmail, toName, subject, bodyText, eventType, false, "SMTP host not configured");
        return false;
    }

    QSslSocket socket;
    socket.connectToHost(config.host, static_cast<quint16>(config.port));
    if (!socket.waitForConnected(6000)) {
        const QString err = "Connection to SMTP server timed out: " + socket.errorString();
        if (error) *error = err;
        logNotification(toEmail, toName, subject, bodyText, eventType, false, err);
        return false;
    }

    auto readResponse = [&socket](int expectedCode) -> bool {
        if (!socket.waitForReadyRead(6000)) return false;
        QByteArray reply = socket.readAll();
        return reply.startsWith(QByteArray::number(expectedCode));
    };

    auto sendCommand = [&socket, &readResponse](const QByteArray &cmd, int expectedCode) -> bool {
        socket.write(cmd + "\r\n");
        if (!socket.waitForBytesWritten(4000)) return false;
        return readResponse(expectedCode);
    };

    if (!readResponse(220)) {
        const QString err = "SMTP server did not return greeting 220.";
        if (error) *error = err;
        logNotification(toEmail, toName, subject, bodyText, eventType, false, err);
        return false;
    }

    sendCommand("EHLO localhost", 250);

    if (config.useTls) {
        if (sendCommand("STARTTLS", 220)) {
            socket.startClientEncryption();
            if (socket.waitForEncrypted(6000)) {
                sendCommand("EHLO localhost", 250);
            }
        }
    }

    if (!config.username.isEmpty() && !config.password.isEmpty()) {
        if (sendCommand("AUTH LOGIN", 334)) {
            sendCommand(config.username.toUtf8().toBase64(), 334);
            if (!sendCommand(config.password.toUtf8().toBase64(), 235)) {
                const QString err = "SMTP Authentication failed.";
                if (error) *error = err;
                logNotification(toEmail, toName, subject, bodyText, eventType, false, err);
                return false;
            }
        }
    }

    if (!sendCommand("MAIL FROM:<" + config.fromEmail.toUtf8() + ">", 250)) {
        const QString err = "SMTP MAIL FROM rejected.";
        if (error) *error = err;
        logNotification(toEmail, toName, subject, bodyText, eventType, false, err);
        return false;
    }

    if (!sendCommand("RCPT TO:<" + toEmail.toUtf8() + ">", 250)) {
        const QString err = "SMTP RCPT TO rejected for recipient: " + toEmail;
        if (error) *error = err;
        logNotification(toEmail, toName, subject, bodyText, eventType, false, err);
        return false;
    }

    if (!sendCommand("DATA", 354)) {
        const QString err = "SMTP DATA command rejected.";
        if (error) *error = err;
        logNotification(toEmail, toName, subject, bodyText, eventType, false, err);
        return false;
    }

    QByteArray msg;
    msg += "From: " + (config.fromName.isEmpty() ? config.fromEmail.toUtf8() : ("\"" + config.fromName.toUtf8() + "\" <" + config.fromEmail.toUtf8() + ">")) + "\r\n";
    msg += "To: " + (toName.isEmpty() ? toEmail.toUtf8() : ("\"" + toName.toUtf8() + "\" <" + toEmail.toUtf8() + ">")) + "\r\n";
    msg += "Subject: " + subject.toUtf8() + "\r\n";
    msg += "Date: " + QDateTime::currentDateTime().toString(Qt::RFC2822Date).toUtf8() + "\r\n";
    msg += "MIME-Version: 1.0\r\n";
    msg += "Content-Type: text/plain; charset=utf-8\r\n\r\n";
    msg += bodyText.toUtf8() + "\r\n.\r\n";

    socket.write(msg);
    socket.waitForBytesWritten(6000);
    const bool delivered = readResponse(250);

    sendCommand("QUIT", 221);
    socket.disconnectFromHost();

    if (delivered) {
        logNotification(toEmail, toName, subject, bodyText, eventType, true, QString());
        if (error) error->clear();
        return true;
    } else {
        const QString err = "SMTP server did not accept email content.";
        if (error) *error = err;
        logNotification(toEmail, toName, subject, bodyText, eventType, false, err);
        return false;
    }
}

void EmailService::logNotification(const QString &toEmail,
                                   const QString &toName,
                                   const QString &subject,
                                   const QString &body,
                                   const QString &eventType,
                                   bool success,
                                   const QString &error)
{
    try {
        if (!db_.isConnected() && !db_.connect(nullptr)) return;
        std::unique_ptr<sql::PreparedStatement> stmt(db_.connection().prepareStatement(
            "INSERT INTO email_notifications_log (recipient_email, recipient_name, subject, body_text, event_type, status, error_message) "
            "VALUES (?, ?, ?, ?, ?, ?, ?)"));
        stmt->setString(1, toEmail.trimmed().toUtf8().toStdString());
        if (toName.isEmpty()) stmt->setNull(2, sql::DataType::VARCHAR);
        else stmt->setString(2, toName.trimmed().toUtf8().toStdString());
        stmt->setString(3, subject.toUtf8().toStdString());
        stmt->setString(4, body.toUtf8().toStdString());
        stmt->setString(5, eventType.toUtf8().toStdString());
        stmt->setString(6, success ? "SENT" : "FAILED");
        if (error.isEmpty()) stmt->setNull(7, sql::DataType::VARCHAR);
        else stmt->setString(7, error.left(500).toUtf8().toStdString());
        stmt->executeUpdate();
    } catch (...) { /* Non-critical audit table insert fallback */ }
}

bool EmailService::sendLeaveNotification(const QString &toEmail,
                                         const QString &studentName,
                                         const QString &status,
                                         const QString &comments,
                                         QString *error)
{
    SmtpConfig cfg;
    loadConfig(&cfg);
    const QString subject = QString("Hostel Leave Application %1").arg(status.toUpper());
    const QString body = QString("Dear %1,\n\nYour hostel leave application has been %2.\nRemarks: %3\n\nSincerely,\nHostel Administration\n")
        .arg(studentName, status.toUpper(), comments.isEmpty() ? "None" : comments);
    return sendEmail(cfg, toEmail, studentName, subject, body, "LEAVE_STATUS", error);
}

bool EmailService::sendComplaintNotification(const QString &toEmail,
                                             const QString &studentName,
                                             const QString &category,
                                             const QString &status,
                                             const QString &resolution,
                                             QString *error)
{
    SmtpConfig cfg;
    loadConfig(&cfg);
    const QString subject = QString("Hostel Complaint Update: %1 - %2").arg(category, status.toUpper());
    const QString body = QString("Dear %1,\n\nYour complaint regarding %2 is now %3.\nResolution Notes: %4\n\nSincerely,\nHostel Administration\n")
        .arg(studentName, category, status.toUpper(), resolution.isEmpty() ? "In progress" : resolution);
    return sendEmail(cfg, toEmail, studentName, subject, body, "COMPLAINT_UPDATE", error);
}

bool EmailService::sendPaymentNotification(const QString &toEmail,
                                           const QString &studentName,
                                           double amount,
                                           const QString &receiptId,
                                           const QString &paymentType,
                                           QString *error)
{
    SmtpConfig cfg;
    loadConfig(&cfg);
    const QString subject = QString("Official Payment Receipt - Receipt #%1").arg(receiptId);
    const QString body = QString("Dear %1,\n\nThank you for your payment of INR %2 for %3.\nReceipt ID: %4\nStatus: COMPLETED\n\nSincerely,\nHostel Finance Office\n")
        .arg(studentName).arg(amount, 0, 'f', 2).arg(paymentType, receiptId);
    return sendEmail(cfg, toEmail, studentName, subject, body, "PAYMENT_RECEIPT", error);
}
