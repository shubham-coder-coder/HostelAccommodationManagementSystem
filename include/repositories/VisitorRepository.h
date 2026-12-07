#pragma once

#include "database/DatabaseManager.h"
#include "models/Visitor.h"

#include <optional>
#include <vector>
#include <QString>

class VisitorRepository
{
public:
    explicit VisitorRepository(DatabaseManager &db);

    // Create visitor master record if needed, then create an entry (INSIDE).
    bool registerVisit(const QString &visitorName, const QString &phone,
                       qint64 studentId, const QString &relationship,
                       const QString &purpose, const QString &notes,
                       qint64 recordedByUserId, QString *error = nullptr);

    bool recordExit(qint64 visitorEntryId, QString *error = nullptr);

    std::vector<VisitorEntry> listCurrentlyInside(QString *error = nullptr);
    std::vector<VisitorEntry> listHistory(int limit = 200, QString *error = nullptr);
    std::vector<VisitorEntry> listByStudent(qint64 studentId, QString *error = nullptr);

private:
    VisitorEntry mapEntryRow(sql::ResultSet &rs);
    DatabaseManager &db_;
};
