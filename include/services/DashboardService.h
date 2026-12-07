#pragma once

#include "database/DatabaseManager.h"

#include <QString>

struct DashboardStats {
    int totalStudents = 0;
    int totalRooms = 0;
    int availableRooms = 0;
    int fullRooms = 0;
    int maintenanceRooms = 0;
    int totalCapacity = 0;
    int occupiedBeds = 0;
    int availableBeds = 0;
    int pendingComplaints = 0;
    int pendingLeave = 0;
    int visitorsInside = 0;
    double occupancyPercent = 0.0;
};

class DashboardService
{
public:
    explicit DashboardService(DatabaseManager &db);
    DashboardStats loadStats(QString *error = nullptr);

private:
    DatabaseManager &db_;
};
