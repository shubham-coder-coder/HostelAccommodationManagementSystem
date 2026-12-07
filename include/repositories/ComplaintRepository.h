#pragma once

#include "database/DatabaseManager.h"
#include "models/Complaint.h"

#include <optional>
#include <vector>
#include <QString>

class ComplaintRepository
{
public:
    explicit ComplaintRepository(DatabaseManager &db);

    std::optional<Complaint> findById(qint64 complaintId, QString *error = nullptr);
    std::vector<Complaint> listAll(QString *error = nullptr);
    std::vector<Complaint> listByStudent(qint64 studentId, QString *error = nullptr);
    std::vector<Complaint> listByStatus(const QString &status, QString *error = nullptr);

    bool insert(Complaint &complaint, QString *error = nullptr);
    bool updateStatus(qint64 complaintId, const QString &status,
                      const QString &resolutionComment, QString *error = nullptr);

private:
    Complaint mapRow(sql::ResultSet &rs);
    DatabaseManager &db_;
};
