#include "services/DashboardService.h"
#include "common/Session.h"
#include <memory>

DashboardService::DashboardService(DatabaseManager &db) : db_(db) {}

DashboardStats DashboardService::loadStats(QString *error)
{
    DashboardStats s;
    if (!Session::instance().isAdmin() && !Session::instance().isWarden()) {
        if (error) *error = QStringLiteral("Not authorised to view dashboard statistics.");
        return s;
    }
    try {
        auto queryInt = [&](const char *sql) -> int {
            std::unique_ptr<sql::Statement> st(db_.connection().createStatement());
            std::unique_ptr<sql::ResultSet> rs(st->executeQuery(sql));
            if (rs->next()) return rs->getInt(1);
            return 0;
        };

        s.totalStudents = queryInt(
            "SELECT COUNT(*) FROM active_students WHERE status = 'ACTIVE'");
        s.totalRooms = queryInt(
            "SELECT COUNT(*) FROM rooms WHERE is_active = TRUE");
        s.availableRooms = queryInt(
            "SELECT COUNT(*) FROM rooms WHERE is_active = TRUE AND status = 'AVAILABLE'");
        s.fullRooms = queryInt(
            "SELECT COUNT(*) FROM rooms WHERE is_active = TRUE AND status = 'FULL'");
        s.maintenanceRooms = queryInt(
            "SELECT COUNT(*) FROM rooms WHERE is_active = TRUE AND status = 'MAINTENANCE'");
        s.totalCapacity = queryInt(
            "SELECT COALESCE(SUM(capacity), 0) FROM rooms WHERE is_active = TRUE");
        s.occupiedBeds = queryInt(
            "SELECT COALESCE(SUM(occupied_beds), 0) FROM rooms WHERE is_active = TRUE");
        s.availableBeds = s.totalCapacity - s.occupiedBeds;
        if (s.availableBeds < 0) s.availableBeds = 0;
        s.pendingComplaints = queryInt(
            "SELECT COUNT(*) FROM complaints WHERE status IN ('SUBMITTED', 'IN_PROGRESS')");
        s.pendingLeave = queryInt(
            "SELECT COUNT(*) FROM leave_requests WHERE status = 'PENDING'");
        s.visitorsInside = queryInt(
            "SELECT COUNT(*) FROM visitor_entries WHERE status = 'INSIDE'");
        if (s.totalCapacity > 0)
            s.occupancyPercent = (100.0 * s.occupiedBeds) / s.totalCapacity;
    } catch (const sql::SQLException &ex) {
        // Do not expose SQL text, schema names, or driver diagnostics to the UI.
        if (error)
            *error = QStringLiteral("Dashboard statistics are temporarily unavailable. Please try again or contact the administrator.");
    }
    return s;
}
