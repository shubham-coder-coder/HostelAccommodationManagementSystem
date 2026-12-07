#pragma once

#include "database/DatabaseManager.h"
#include "models/Complaint.h"
#include "repositories/ComplaintRepository.h"

#include <vector>
#include <QString>

class ComplaintService
{
public:
    explicit ComplaintService(DatabaseManager &db);

    bool submitComplaint(qint64 studentId, const QString &category,
                         const QString &description, const QString &priority,
                         std::optional<qint64> roomId, QString *error = nullptr);

    bool updateStatus(qint64 complaintId, const QString &status,
                      const QString &resolutionComment, QString *error = nullptr);

    std::vector<Complaint> listAll(QString *error = nullptr);
    std::vector<Complaint> listByStudent(qint64 studentId, QString *error = nullptr);
    std::vector<Complaint> listOpen(QString *error = nullptr);

private:
    DatabaseManager &db_;
    ComplaintRepository complaintRepo_;
};
