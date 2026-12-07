#include "services/VisitorService.h"
#include "common/Session.h"
#include "common/PersonValidation.h"

VisitorService::VisitorService(DatabaseManager &db)
    : db_(db), visitorRepo_(db) {}

bool VisitorService::registerVisit(const QString &visitorName, const QString &phone,
                                   qint64 studentId, const QString &relationship,
                                   const QString &purpose, const QString &notes,
                                   QString *error)
{
    if (!Session::instance().canManageVisitors()) {
        if (error) *error = QStringLiteral("You are not authorised to register visitors.");
        return false;
    }
    const QString problem = PersonValidation::contact(visitorName, phone);
    if (!problem.isEmpty()) {
        if (error) *error = problem;
        return false;
    }
    if (purpose.trimmed().isEmpty()) {
        if (error) *error = QStringLiteral("Purpose of visit is required.");
        return false;
    }
    return visitorRepo_.registerVisit(visitorName.trimmed(), phone.trimmed(), studentId,
                                      relationship.trimmed().isEmpty()
                                          ? QStringLiteral("Guest")
                                          : relationship.trimmed(),
                                      purpose.trimmed(), notes,
                                      Session::instance().userId(), error);
}

bool VisitorService::recordExit(qint64 visitorEntryId, QString *error)
{
    if (!Session::instance().canManageVisitors()) {
        if (error) *error = QStringLiteral("You are not authorised to record exits.");
        return false;
    }
    return visitorRepo_.recordExit(visitorEntryId, error);
}

std::vector<VisitorEntry> VisitorService::listCurrentlyInside(QString *error)
{
    if (!Session::instance().canManageVisitors()) {
        if (error) *error = QStringLiteral("Not authorised to view visitor records.");
        return {};
    }
    return visitorRepo_.listCurrentlyInside(error);
}

std::vector<VisitorEntry> VisitorService::listHistory(QString *error)
{
    if (!Session::instance().canManageVisitors()) {
        if (error) *error = QStringLiteral("Not authorised to view visitor history.");
        return {};
    }
    return visitorRepo_.listHistory(200, error);
}
