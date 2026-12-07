#pragma once

#include "auth/UserSession.h"
#include <QMainWindow>

class DatabaseManager;
class QLabel;
class QTableWidget;
class QTabWidget;

// Student-only UI. Every database query is scoped to the authenticated session's
// linked student_id; student_id is never accepted from editable UI input.
class StudentPortalWindow final : public QMainWindow
{
    Q_OBJECT
public:
    explicit StudentPortalWindow(const UserSession &session, QWidget *parent = nullptr);

private:
    bool checkActiveSession(DatabaseManager &db);
    void loadProfile();
    void loadRoom();
    void loadPayments();
    void loadAttendance();
    void loadAcademics();
    void loadComplaints();
    void loadLeaveRequests();
    void submitComplaint();
    void submitLeaveRequest();
    void logout();
    void showError(const QString &context, const QString &error);
    QTableWidget *makeTable(const QStringList &headers, QWidget *parent);

    UserSession session_;
    QLabel *profileLabel_ = nullptr;
    QLabel *roomLabel_ = nullptr;
    QLabel *statusLabel_ = nullptr;
    QTableWidget *paymentsTable_ = nullptr;
    QTableWidget *attendanceTable_ = nullptr;
    QTableWidget *academicsTable_ = nullptr;
    QTableWidget *complaintsTable_ = nullptr;
    QTableWidget *leaveTable_ = nullptr;
    QTabWidget *tabs_ = nullptr;
};
