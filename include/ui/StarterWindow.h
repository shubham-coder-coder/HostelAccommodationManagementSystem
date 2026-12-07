#pragma once
#include "auth/UserSession.h"
#include <QMainWindow>
#include <functional>

class QLabel; class QPushButton; class QTableWidget; class QTabWidget; class QLineEdit; class QComboBox; class QDateEdit;
class QProgressBar; class QScrollArea;
class OccupancyDonutWidget; class RevenueBarWidget; class ComplaintDonutWidget;

class StarterWindow final : public QMainWindow {
    Q_OBJECT
public:
    explicit StarterWindow(const UserSession &session, QWidget *parent = nullptr);

private:
    bool requireAdmin(const QString &operation) const;
    bool requireStaffOrAdmin(const QString &operation) const;
    void applyRolePermissions();
    void manageUsers();
    void changeOwnPassword();
    void handleLogout();
    void showLoading(bool loading, const QString &statusText = QString());

    UserSession session_;
    void testConnection();
    std::function<void()> refreshDashboard_;
    void refreshResidentRecords();
    void loadStudents(); void loadRooms(); void filterRooms(const QString &text);
    void addStudent(); void editStudent(); void deactivateStudent(); void filterStudents(const QString &text);
    void addRoom(); void editRoom(); void deleteRoom();
    void loadAllocations(); void filterAllocations(const QString &text); void allocateRoom(); void vacateAllocation();
    void transferRoomAllocation();
    void loadPayments(); void filterPayments(const QString &text); void recordPayment(); void updateSelectedPaymentStatus();
    void loadComplaints(); void filterComplaints(const QString &text); void addComplaint(); void updateComplaintStatus();
    void loadVisitors(); void filterVisitors(const QString &text); void registerVisitor(); void checkOutVisitor();
    void loadLeaveRequests(); void filterLeaveRequests(const QString &text); void applyLeaveRequest(); void reviewLeaveRequest();
    
    // Attendance & Academic Records
    void loadAttendance();
    void filterAttendance(const QString &text);
    void markDailyAttendance();
    void loadAcademicRecords();
    void filterAcademicRecords(const QString &text);
    void addAcademicRecord();
    void calculateStudentGpa();

    // Reports & Notifications
    void refreshReports(); void exportReportCsv(); void exportCurrentTableCsv(); void exportSelectedPaymentReceipt();
    void exportStudentGatePass();
    void exportStudentNoDuesCertificate();
    void exportFullOccupancyReportPdf();
    void exportPaymentSummaryReportPdf();
    void exportAttendanceReportPdf();
    void exportAcademicTranscriptPdf();
    void showSmtpSettings();

    // Enterprise Tools
    void importStudentsCsv();
    void backupDatabase();
    void restoreDatabase();
    void showAlertsCenter();
    void updateAlertBadge();
    void showMessMenuPlanner();
    void showDietaryAndAttendanceDialog();
    void showVisualBedLayout();
    void showRoomDetailsDialog(const QString &roomNumber, const QString &block);
    void manageStudentPhoto();

    QTableWidget *paymentsTable_ = nullptr; QComboBox *paymentStudent_ = nullptr; QLineEdit *paymentSearch_ = nullptr;
    QTableWidget *complaintsTable_ = nullptr; QLineEdit *complaintSearch_ = nullptr;
    QTableWidget *visitorsTable_ = nullptr; QLineEdit *visitorSearch_ = nullptr;
    QTableWidget *leaveTable_ = nullptr; QLineEdit *leaveSearch_ = nullptr;
    QTableWidget *reportsTable_ = nullptr;
    QTableWidget *studentsTable_ = nullptr; QTableWidget *roomsTable_ = nullptr; QTableWidget *allocationsTable_ = nullptr;
    QLineEdit *studentSearch_ = nullptr; QLineEdit *roomSearch_ = nullptr; QLineEdit *allocationSearch_ = nullptr;
    QComboBox *allocationStudent_ = nullptr; QComboBox *allocationRoom_ = nullptr; QDateEdit *allocationDate_ = nullptr; QLineEdit *allocationNotes_ = nullptr;

    // Attendance & Academic Widgets
    QTableWidget *attendanceTable_ = nullptr; QLineEdit *attendanceSearch_ = nullptr;
    QTableWidget *academicTable_ = nullptr; QLineEdit *academicSearch_ = nullptr;

    QLabel *statusLabel_ = nullptr;
    QProgressBar *progressBar_ = nullptr;
    QPushButton *testButton_ = nullptr;
    QPushButton *alertsButton_ = nullptr;

    OccupancyDonutWidget *occupancyDonut_ = nullptr;
    RevenueBarWidget *revenueBar_ = nullptr;
    ComplaintDonutWidget *complaintDonut_ = nullptr;
    QTabWidget *mainTabs_ = nullptr;
};
