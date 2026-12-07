#pragma once

#include "database/DatabaseManager.h"
#include <QString>
#include <memory>

struct SmtpConfig {
    QString host = "smtp.gmail.com";
    int port = 587;
    QString username;
    QString password;
    QString fromEmail = "hostel-admin@institution.edu";
    QString fromName = "Hostel Administration";
    bool useTls = true;
    bool useSsl = false;
};

class EmailService {
public:
    explicit EmailService(DatabaseManager &db);

    bool loadConfig(SmtpConfig *config, QString *error = nullptr);
    bool saveConfig(const SmtpConfig &config, QString *error = nullptr);

    bool sendEmail(const SmtpConfig &config,
                   const QString &toEmail,
                   const QString &toName,
                   const QString &subject,
                   const QString &bodyText,
                   const QString &eventType,
                   QString *error = nullptr);

    bool sendLeaveNotification(const QString &toEmail,
                               const QString &studentName,
                               const QString &status,
                               const QString &comments,
                               QString *error = nullptr);

    bool sendComplaintNotification(const QString &toEmail,
                                   const QString &studentName,
                                   const QString &category,
                                   const QString &status,
                                   const QString &resolution,
                                   QString *error = nullptr);

    bool sendPaymentNotification(const QString &toEmail,
                                 const QString &studentName,
                                 double amount,
                                 const QString &receiptId,
                                 const QString &paymentType,
                                 QString *error = nullptr);

private:
    DatabaseManager &db_;
    void logNotification(const QString &toEmail,
                         const QString &toName,
                         const QString &subject,
                         const QString &body,
                         const QString &eventType,
                         bool success,
                         const QString &error);
};
