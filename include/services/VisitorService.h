#pragma once

#include "database/DatabaseManager.h"
#include "models/Visitor.h"
#include "repositories/VisitorRepository.h"

#include <vector>
#include <QString>

class VisitorService
{
public:
    explicit VisitorService(DatabaseManager &db);

    bool registerVisit(const QString &visitorName, const QString &phone,
                       qint64 studentId, const QString &relationship,
                       const QString &purpose, const QString &notes,
                       QString *error = nullptr);

    bool recordExit(qint64 visitorEntryId, QString *error = nullptr);

    std::vector<VisitorEntry> listCurrentlyInside(QString *error = nullptr);
    std::vector<VisitorEntry> listHistory(QString *error = nullptr);

private:
    DatabaseManager &db_;
    VisitorRepository visitorRepo_;
};
