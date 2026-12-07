#include "academic/StudyYear.h"
#include "ui/StudentPortalWindow.h"
#include "database/DatabaseConfig.h"
#include "database/DatabaseManager.h"

#include <QDate>
#include <QDateEdit>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHeaderView>
#include <QFont>
#include <QStringList>
#include <QTableWidgetItem>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QStatusBar>
#include <QTabWidget>
#include <QTableWidget>
#include <QTextEdit>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QWidget>
#include <QFrame>
#include <QTimer>
#include <memory>
#include <stdexcept>
#include <mysql/jdbc.h>

namespace {
QString fromSql(const std::string &value) { return QString::fromUtf8(value.data(), static_cast<qsizetype>(value.size())); }
std::string toSql(const QString &value) { const auto bytes = value.toUtf8(); return std::string(bytes.constData(), static_cast<size_t>(bytes.size())); }
void setupTable(QTableWidget *table) {
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setAlternatingRowColors(true);
    table->setWordWrap(false);
    table->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    table->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    table->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    table->horizontalHeader()->setStretchLastSection(true);
    table->horizontalHeader()->setMinimumSectionSize(80);
    table->horizontalHeader()->setDefaultSectionSize(130);
    table->verticalHeader()->setVisible(false);
}
}

StudentPortalWindow::StudentPortalWindow(const UserSession &session, QWidget *parent)
    : QMainWindow(parent), session_(session)
{
    if (!session_.isValid() || !session_.isStudent() || session_.studentId == 0) {
        QTimer::singleShot(0, this, [this] {
            QMessageBox::critical(this, "Student account not linked",
                "This student account is not linked to a student record. Contact the hostel administrator.");
            close();
        });
        return;
    }
    setWindowTitle("HOSTEL ACCOMADATION MANAGEMENT SYSTEM");
    resize(1180, 760);
    setMinimumSize(760, 540);

    auto *central = new QWidget(this);
    auto *root = new QVBoxLayout(central);
    root->setContentsMargins(18, 14, 18, 14);
    root->setSpacing(12);

    auto *header = new QFrame(central);
    header->setObjectName("studentPortalHeader");
    auto *headerLayout = new QHBoxLayout(header);
    auto *headingBox = new QVBoxLayout;
    auto *heading = new QLabel("My Hostel Portal", header);
    QFont headingFont = heading->font(); headingFont.setPointSize(18); headingFont.setBold(true); heading->setFont(headingFont);
    auto *subheading = new QLabel(QString("Signed in as %1 · Student ID %2").arg(session_.username).arg(session_.studentId), header);
    subheading->setWordWrap(true);
    headingBox->addWidget(heading); headingBox->addWidget(subheading);
    headerLayout->addLayout(headingBox, 1);
    auto *refreshButton = new QPushButton("Refresh all", header);
    auto *logoutButton = new QPushButton("Log out", header);
    headerLayout->addWidget(refreshButton); headerLayout->addWidget(logoutButton);
    root->addWidget(header);

    profileLabel_ = new QLabel("Loading your profile…", central);
    profileLabel_->setWordWrap(true);
    profileLabel_->setTextInteractionFlags(Qt::TextSelectableByMouse);
    root->addWidget(profileLabel_);

    tabs_ = new QTabWidget(central);
    root->addWidget(tabs_, 1);

    auto *roomPage = new QWidget(tabs_); auto *roomLayout = new QVBoxLayout(roomPage);
    roomLabel_ = new QLabel("Loading room allocation…", roomPage); roomLabel_->setWordWrap(true);
    roomLayout->addWidget(roomLabel_); roomLayout->addStretch(1);
    tabs_->addTab(roomPage, "My Room");

    auto makeDataPage = [this](const QString &title, QTableWidget **target, const QStringList &headers) {
        auto *page = new QWidget(tabs_); auto *layout = new QVBoxLayout(page);
        auto *top = new QHBoxLayout; auto *label = new QLabel(title, page);
        QFont f = label->font(); f.setBold(true); f.setPointSize(f.pointSize() + 1); label->setFont(f);
        auto *refresh = new QPushButton("Refresh", page); top->addWidget(label); top->addStretch(); top->addWidget(refresh);
        layout->addLayout(top); *target = makeTable(headers, page); layout->addWidget(*target, 1);
        connect(refresh, &QPushButton::clicked, this, [this, title] {
            if (title == "Payments") loadPayments();
            else if (title == "Attendance") loadAttendance();
            else if (title == "Academic records") loadAcademics();
            else if (title == "Complaints") loadComplaints();
            else if (title == "Leave requests") loadLeaveRequests();
        });
        tabs_->addTab(page, title);
    };
    makeDataPage("Payments", &paymentsTable_, {"Payment ID", "Date", "Amount", "Method", "Type", "Status", "Reference"});
    makeDataPage("Attendance", &attendanceTable_, {"Date", "Status", "Notes"});
    makeDataPage("Academic records", &academicsTable_, {"Semester", "Year", "Course code", "Course", "Credits", "Marks", "Grade", "Grade point"});

    auto *complaintPage = new QWidget(tabs_); auto *complaintLayout = new QVBoxLayout(complaintPage);
    auto *complaintTop = new QHBoxLayout; auto *complaintTitle = new QLabel("My complaints", complaintPage);
    auto *newComplaint = new QPushButton("Submit complaint", complaintPage); auto *refreshComplaints = new QPushButton("Refresh", complaintPage);
    complaintTop->addWidget(complaintTitle); complaintTop->addStretch(); complaintTop->addWidget(newComplaint); complaintTop->addWidget(refreshComplaints);
    complaintLayout->addLayout(complaintTop); complaintsTable_ = makeTable({"ID", "Category", "Description", "Priority", "Status", "Submitted", "Staff response"}, complaintPage); complaintLayout->addWidget(complaintsTable_, 1);
    tabs_->addTab(complaintPage, "Complaints");
    connect(newComplaint, &QPushButton::clicked, this, &StudentPortalWindow::submitComplaint);
    connect(refreshComplaints, &QPushButton::clicked, this, &StudentPortalWindow::loadComplaints);

    auto *leavePage = new QWidget(tabs_); auto *leaveLayout = new QVBoxLayout(leavePage);
    auto *leaveTop = new QHBoxLayout; auto *leaveTitle = new QLabel("My leave requests", leavePage);
    auto *newLeave = new QPushButton("Apply for leave", leavePage); auto *refreshLeave = new QPushButton("Refresh", leavePage);
    leaveTop->addWidget(leaveTitle); leaveTop->addStretch(); leaveTop->addWidget(newLeave); leaveTop->addWidget(refreshLeave);
    leaveLayout->addLayout(leaveTop); leaveTable_ = makeTable({"ID", "From", "To", "Reason", "Status", "Applied", "Staff comment"}, leavePage); leaveLayout->addWidget(leaveTable_, 1);
    tabs_->addTab(leavePage, "Leave requests");
    connect(newLeave, &QPushButton::clicked, this, &StudentPortalWindow::submitLeaveRequest);
    connect(refreshLeave, &QPushButton::clicked, this, &StudentPortalWindow::loadLeaveRequests);

    statusLabel_ = new QLabel("Ready", central); statusLabel_->setWordWrap(true); root->addWidget(statusLabel_);
    setCentralWidget(central);
    setStyleSheet(R"QSS(
      QMainWindow, QWidget { font-family: "Segoe UI", Arial, sans-serif; font-size: 10pt; }
      QFrame#studentPortalHeader { background: palette(alternate-base); border: 1px solid palette(mid); border-radius: 10px; }
      QTabWidget::pane { border: 1px solid palette(mid); border-radius: 6px; }
      QPushButton { padding: 7px 12px; min-height: 22px; }
      QTableWidget { gridline-color: palette(mid); }
    )QSS");
    connect(refreshButton, &QPushButton::clicked, this, [this] {
        loadProfile(); loadRoom(); loadPayments(); loadAttendance(); loadAcademics(); loadComplaints(); loadLeaveRequests();
    });
    connect(logoutButton, &QPushButton::clicked, this, &StudentPortalWindow::logout);
    statusBar()->showMessage("Student data is scoped to your linked student record.");
    loadProfile(); loadRoom(); loadPayments(); loadAttendance(); loadAcademics(); loadComplaints(); loadLeaveRequests();
}

QTableWidget *StudentPortalWindow::makeTable(const QStringList &headers, QWidget *parent) {
    auto *table = new QTableWidget(0, headers.size(), parent);
    table->setHorizontalHeaderLabels(headers); setupTable(table); return table;
}

void StudentPortalWindow::showError(const QString &context, const QString &error) {
    if (statusLabel_) statusLabel_->setText(context + ": " + error);
    QMessageBox::warning(this, context, error);
}

bool StudentPortalWindow::checkActiveSession(DatabaseManager &db) {
    std::unique_ptr<sql::PreparedStatement> check(db.connection().prepareStatement(
        "SELECT 1 FROM active_students s JOIN app_users u ON s.app_user_id=u.user_id "
        "WHERE s.student_id=? AND u.user_id=? AND u.role='STUDENT'"));
    check->setUInt64(1, session_.studentId);
    check->setUInt64(2, session_.userId);
    std::unique_ptr<sql::ResultSet> row(check->executeQuery());
    if (row->next()) return true;
    centralWidget()->setEnabled(false);
    centralWidget()->hide();
    statusBar()->showMessage("This student session is no longer active. Please close the application.");
    return false;
}

void StudentPortalWindow::loadProfile() {
    QString error;
    try {
        DatabaseManager db(DatabaseConfig::load()); if (!db.connect(&error)) { showError("Profile unavailable", error); return; }
        if (!checkActiveSession(db)) return;
        std::unique_ptr<sql::PreparedStatement> st(db.connection().prepareStatement(
            "SELECT student_id, full_name, usn, status, phone, email, department, semester "
            "FROM active_students WHERE student_id = ? LIMIT 1"));
        st->setUInt64(1, session_.studentId); std::unique_ptr<sql::ResultSet> rs(st->executeQuery());
        if (!rs->next()) { profileLabel_->setText("No student record is linked to this account. Contact the administrator."); return; }
        const QString email = rs->isNull("email") ? QStringLiteral("Not provided") : fromSql(rs->getString("email"));
        const QString phone = rs->isNull("phone") ? QStringLiteral("Not provided") : fromSql(rs->getString("phone"));
        const QString department = rs->isNull("department") ? QStringLiteral("Not provided") : fromSql(rs->getString("department"));
        const QString semester = rs->isNull("semester") ? QStringLiteral("Not provided") : fromSql(rs->getString("semester"));
        const QString academicYear = QString::fromLatin1(StudyYear::label(rs->isNull("semester") ? 0 : rs->getInt("semester")));
        profileLabel_->setText(QString("<b>%1</b> · USN: %2 · Account status: %3<br>Phone: %4 · Email: %5<br>Department: %6 · Semester: %7 · B.E. year of study: %8")
            .arg(fromSql(rs->getString("full_name")).toHtmlEscaped(), fromSql(rs->getString("usn")).toHtmlEscaped(),
                 fromSql(rs->getString("status")).toHtmlEscaped(), phone.toHtmlEscaped(), email.toHtmlEscaped(),
                 department.toHtmlEscaped(), semester.toHtmlEscaped(), academicYear.toHtmlEscaped()));
        statusLabel_->setText("Profile refreshed.");
    } catch (const sql::SQLException &) { showError("Profile unavailable", QStringLiteral("Your profile could not be loaded. Please try again later.")); }
}

void StudentPortalWindow::loadRoom() {
    QString error;
    try {
        DatabaseManager db(DatabaseConfig::load()); if (!db.connect(&error)) { roomLabel_->setText("Room information unavailable: " + error); return; }
        if (!checkActiveSession(db)) return;
        std::unique_ptr<sql::PreparedStatement> st(db.connection().prepareStatement(
            "SELECT r.block_name, r.room_number, r.monthly_fee, a.allocation_date "
            "FROM allocations a JOIN rooms r ON r.room_id = a.room_id "
            "WHERE a.student_id = ? AND a.status = 'ACTIVE' ORDER BY a.allocation_date DESC LIMIT 1"));
        st->setUInt64(1, session_.studentId); std::unique_ptr<sql::ResultSet> rs(st->executeQuery());
        if (rs->next()) roomLabel_->setText(QString("Current allocation: <b>%1 · Room %2</b><br>Monthly fee: %3<br>Allocated on: %4")
            .arg(fromSql(rs->getString("block_name")).toHtmlEscaped(), fromSql(rs->getString("room_number")).toHtmlEscaped(),
                 QString::number(rs->getDouble("monthly_fee"), 'f', 2), fromSql(rs->getString("allocation_date")).toHtmlEscaped()));
        else roomLabel_->setText("You do not currently have an active room allocation. Contact the hostel office.");
    } catch (const sql::SQLException &) { roomLabel_->setText(QStringLiteral("Room information is currently unavailable.")); }
}

void StudentPortalWindow::loadPayments() {
    paymentsTable_->setRowCount(0);
    try {
        QString error; DatabaseManager db(DatabaseConfig::load()); if (!db.connect(&error)) throw std::runtime_error(error.toStdString());
        if (!checkActiveSession(db)) return;
        std::unique_ptr<sql::PreparedStatement> st(db.connection().prepareStatement(
            "SELECT payment_id, payment_date, amount, payment_method, payment_type, status, COALESCE(transaction_reference,'') AS reference "
            "FROM payments WHERE student_id = ? ORDER BY payment_date DESC, payment_id DESC"));
        st->setUInt64(1, session_.studentId); std::unique_ptr<sql::ResultSet> rs(st->executeQuery());
        while (rs->next()) { int row = paymentsTable_->rowCount(); paymentsTable_->insertRow(row);
            const QStringList values{fromSql(rs->getString("payment_id")), fromSql(rs->getString("payment_date")), QString::number(rs->getDouble("amount"),'f',2), fromSql(rs->getString("payment_method")), fromSql(rs->getString("payment_type")), fromSql(rs->getString("status")), fromSql(rs->getString("reference"))};
            for (int c=0;c<values.size();++c) paymentsTable_->setItem(row,c,new QTableWidgetItem(values[c])); }
    } catch (const std::exception &ex) { statusLabel_->setText(QStringLiteral("Payments are currently unavailable.")); }
}

void StudentPortalWindow::loadAttendance() {
    attendanceTable_->setRowCount(0);
    try {
        QString error; DatabaseManager db(DatabaseConfig::load()); if (!db.connect(&error)) throw std::runtime_error(error.toStdString());
        if (!checkActiveSession(db)) return;
        std::unique_ptr<sql::PreparedStatement> st(db.connection().prepareStatement(
            "SELECT attendance_date, attendance_status, COALESCE(notes,'') AS notes FROM attendance_records "
            "WHERE student_id = ? ORDER BY attendance_date DESC LIMIT 366"));
        st->setUInt64(1, session_.studentId); std::unique_ptr<sql::ResultSet> rs(st->executeQuery());
        while (rs->next()) { int row=attendanceTable_->rowCount(); attendanceTable_->insertRow(row); const QStringList v{fromSql(rs->getString("attendance_date")),fromSql(rs->getString("attendance_status")),fromSql(rs->getString("notes"))}; for(int c=0;c<v.size();++c) attendanceTable_->setItem(row,c,new QTableWidgetItem(v[c])); }
    } catch (const std::exception &ex) { statusLabel_->setText(QStringLiteral("Attendance records are currently unavailable.")); }
}

void StudentPortalWindow::loadAcademics() {
    academicsTable_->setRowCount(0);
    try {
        QString error; DatabaseManager db(DatabaseConfig::load()); if (!db.connect(&error)) throw std::runtime_error(error.toStdString());
        if (!checkActiveSession(db)) return;
        std::unique_ptr<sql::PreparedStatement> st(db.connection().prepareStatement(
            "SELECT semester, academic_year, course_code, course_name, credits, marks, letter_grade, grade_point "
            "FROM academic_records WHERE student_id = ? ORDER BY semester, course_code"));
        st->setUInt64(1, session_.studentId); std::unique_ptr<sql::ResultSet> rs(st->executeQuery());
        while (rs->next()) { int row=academicsTable_->rowCount(); academicsTable_->insertRow(row); const QStringList v{fromSql(rs->getString("semester")),fromSql(rs->getString("academic_year")),fromSql(rs->getString("course_code")),fromSql(rs->getString("course_name")),QString::number(rs->getDouble("credits"),'f',1),QString::number(rs->getDouble("marks"),'f',1),fromSql(rs->getString("letter_grade")),QString::number(rs->getDouble("grade_point"),'f',2)}; for(int c=0;c<v.size();++c) academicsTable_->setItem(row,c,new QTableWidgetItem(v[c])); }
    } catch (const std::exception &ex) { statusLabel_->setText(QStringLiteral("Academic records are currently unavailable.")); }
}

void StudentPortalWindow::loadComplaints() {
    complaintsTable_->setRowCount(0);
    try {
        QString error; DatabaseManager db(DatabaseConfig::load()); if (!db.connect(&error)) throw std::runtime_error(error.toStdString());
        if (!checkActiveSession(db)) return;
        std::unique_ptr<sql::PreparedStatement> st(db.connection().prepareStatement(
            "SELECT complaint_id, category, description, priority, status, complaint_date, COALESCE(resolution_comment,'') AS staff_response "
            "FROM complaints WHERE student_id = ? ORDER BY complaint_date DESC, complaint_id DESC"));
        st->setUInt64(1, session_.studentId); std::unique_ptr<sql::ResultSet> rs(st->executeQuery());
        while (rs->next()) { int row=complaintsTable_->rowCount(); complaintsTable_->insertRow(row); const QStringList v{fromSql(rs->getString("complaint_id")),fromSql(rs->getString("category")),fromSql(rs->getString("description")),fromSql(rs->getString("priority")),fromSql(rs->getString("status")),fromSql(rs->getString("complaint_date")),fromSql(rs->getString("staff_response"))}; for(int c=0;c<v.size();++c) complaintsTable_->setItem(row,c,new QTableWidgetItem(v[c])); }
    } catch (const std::exception &ex) { statusLabel_->setText(QStringLiteral("Complaint information is currently unavailable.")); }
}

void StudentPortalWindow::loadLeaveRequests() {
    leaveTable_->setRowCount(0);
    try {
        QString error; DatabaseManager db(DatabaseConfig::load()); if (!db.connect(&error)) throw std::runtime_error(error.toStdString());
        if (!checkActiveSession(db)) return;
        std::unique_ptr<sql::PreparedStatement> st(db.connection().prepareStatement(
            "SELECT leave_id, from_date, to_date, reason, status, applied_at, COALESCE(approval_comment,'') AS staff_comment "
            "FROM leave_requests WHERE student_id = ? ORDER BY applied_at DESC, leave_id DESC"));
        st->setUInt64(1, session_.studentId); std::unique_ptr<sql::ResultSet> rs(st->executeQuery());
        while (rs->next()) { int row=leaveTable_->rowCount(); leaveTable_->insertRow(row); const QStringList v{fromSql(rs->getString("leave_id")),fromSql(rs->getString("from_date")),fromSql(rs->getString("to_date")),fromSql(rs->getString("reason")),fromSql(rs->getString("status")),fromSql(rs->getString("applied_at")),fromSql(rs->getString("staff_comment"))}; for(int c=0;c<v.size();++c) leaveTable_->setItem(row,c,new QTableWidgetItem(v[c])); }
    } catch (const std::exception &ex) { statusLabel_->setText(QStringLiteral("Leave request information is currently unavailable.")); }
}

void StudentPortalWindow::submitComplaint() {
    QDialog dialog(this); dialog.setWindowTitle("Submit complaint"); QFormLayout form(&dialog);
    QComboBox category(&dialog); category.addItems({"ELECTRICAL", "PLUMBING", "CLEANING", "FURNITURE", "INTERNET", "OTHER"});
    QComboBox priority(&dialog); priority.addItems({"LOW", "MEDIUM", "HIGH", "URGENT"});
    QTextEdit description(&dialog); description.setPlaceholderText("Describe the issue (required)"); description.setMinimumHeight(110);
    form.addRow("Category", &category); form.addRow("Priority", &priority); form.addRow("Description", &description);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, &dialog); form.addRow(buttons);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept); connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    if (dialog.exec() != QDialog::Accepted) return;
    const QString text = description.toPlainText().trimmed(); if (text.isEmpty() || text.size() > 4000) { QMessageBox::warning(this,"Invalid complaint","Description is required and must be at most 4000 characters."); return; }
    try {
        QString error; DatabaseManager db(DatabaseConfig::load()); if (!db.connect(&error)) throw std::runtime_error(error.toStdString());
        if (!checkActiveSession(db)) return;
        std::unique_ptr<sql::PreparedStatement> st(db.connection().prepareStatement("INSERT INTO complaints (student_id, category, description, priority, status, complaint_date) VALUES (?, ?, ?, ?, 'SUBMITTED', CURRENT_TIMESTAMP)"));
        st->setUInt64(1, session_.studentId); st->setString(2,toSql(category.currentText())); st->setString(3,toSql(text)); st->setString(4,toSql(priority.currentText())); st->executeUpdate();
        statusLabel_->setText("Complaint submitted."); loadComplaints();
    } catch (const std::exception &ex) { showError("Could not submit complaint", QStringLiteral("Your complaint could not be submitted. Please try again later.")); }
}

void StudentPortalWindow::submitLeaveRequest() {
    QDialog dialog(this); dialog.setWindowTitle("Apply for leave"); QFormLayout form(&dialog);
    QDateEdit from(&dialog), to(&dialog); from.setCalendarPopup(true); to.setCalendarPopup(true); from.setDate(QDate::currentDate()); to.setDate(QDate::currentDate()); from.setMinimumDate(QDate::currentDate()); to.setMinimumDate(QDate::currentDate());
    QTextEdit reason(&dialog); reason.setPlaceholderText("Reason for leave (required)"); reason.setMinimumHeight(90);
    form.addRow("From", &from); form.addRow("To", &to); form.addRow("Reason", &reason);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, &dialog); form.addRow(buttons);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept); connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    if (dialog.exec() != QDialog::Accepted) return;
    const QString why=reason.toPlainText().trimmed(); if (!from.date().isValid() || !to.date().isValid() || to.date()<from.date() || why.isEmpty() || why.size()>2000) { QMessageBox::warning(this,"Invalid leave request","Choose a valid date range and enter a reason of at most 2000 characters."); return; }
    try {
        QString error; DatabaseManager db(DatabaseConfig::load()); if (!db.connect(&error)) throw std::runtime_error(error.toStdString());
        if (!checkActiveSession(db)) return;
        std::unique_ptr<sql::PreparedStatement> st(db.connection().prepareStatement("INSERT INTO leave_requests (student_id, from_date, to_date, reason, status, applied_at) VALUES (?, ?, ?, ?, 'PENDING', CURRENT_TIMESTAMP)"));
        st->setUInt64(1, session_.studentId); st->setString(2,toSql(from.date().toString(Qt::ISODate))); st->setString(3,toSql(to.date().toString(Qt::ISODate))); st->setString(4,toSql(why)); st->executeUpdate();
        statusLabel_->setText("Leave request submitted."); loadLeaveRequests();
    } catch (const std::exception &ex) { showError("Could not submit leave request", QStringLiteral("Your leave request could not be submitted. Please try again later.")); }
}

void StudentPortalWindow::logout() {
    const auto answer = QMessageBox::question(
        this, "Log out", "End this session and close the application?",
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes) return;
    close(); // The student portal is the main window; closing it ends the process.
}
