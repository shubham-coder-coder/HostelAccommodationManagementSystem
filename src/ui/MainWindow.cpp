#include "ui/MainWindow.h"

#include "common/Session.h"
#include "common/Types.h"
#include "database/DatabaseManager.h"
#include "database/DatabaseTask.h"
#include "services/StudentService.h"
#include "services/RoomService.h"
#include "services/AllocationService.h"
#include "services/PaymentService.h"
#include "services/ComplaintService.h"
#include "services/VisitorService.h"
#include "services/LeaveService.h"

#include <QAbstractItemView>
#include <QComboBox>
#include <QColor>
#include <QDateEdit>
#include <QDateTime>
#include <QFileDialog>
#include <QSaveFile>
#include <QTextStream>
#include <QRegularExpression>
#include <QStringConverter>
#include <QDialog>
#include <QFont>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPalette>
#include <QPrinter>
#include <QTextDocument>
#include <QPushButton>
#include <QStackedWidget>
#include <QTableWidget>
#include <QVBoxLayout>
#include <limits>

MainWindow::MainWindow(DatabaseManager &db, QWidget *parent)
    : QMainWindow(parent)
    , db_(db)
{
    setWindowTitle("Hostel Accommodation Management System");
    resize(1180, 720);
    setMinimumSize(900, 560);
    buildUi();
}

void MainWindow::buildUi()
{
    setStyleSheet(R"(
        QMainWindow {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:1,
                stop:0 #0a0e1a, stop:0.5 #121a2e, stop:1 #0d1526);
            color: #e8eef7;
        }
        QLabel { background: transparent; color: #c5d0e0; }
        QFrame#sidebar {
            background: rgba(255, 255, 255, 0.06);
            border: 1px solid rgba(255, 255, 255, 0.12);
        }
        QListWidget {
            background: transparent;
            border: none;
            color: rgba(200, 220, 255, 0.85);
        }
        QListWidget::item {
            padding: 12px 10px;
            border-radius: 10px;
            margin: 2px 0;
        }
        QListWidget::item:selected {
            background: rgba(56, 189, 248, 0.2);
            color: #7dd3fc;
        }
        QListWidget::item:hover:!selected {
            background: rgba(255, 255, 255, 0.06);
        }
        QPushButton {
            background: rgba(255, 255, 255, 0.08);
            color: #e0eaf8;
            border: 1px solid rgba(255, 255, 255, 0.14);
            border-radius: 12px;
            padding: 10px;
            font-weight: 600;
        }
        QPushButton:hover {
            background: rgba(255, 255, 255, 0.14);
            border-color: rgba(125, 211, 252, 0.45);
        }
        QTableWidget {
            background: rgba(255, 255, 255, 0.04);
            alternate-background-color: rgba(255, 255, 255, 0.02);
            color: #d8e4f4;
            border: 1px solid rgba(255, 255, 255, 0.12);
            border-radius: 14px;
            gridline-color: rgba(255, 255, 255, 0.05);
            selection-background-color: rgba(56, 189, 248, 0.25);
        }
        QHeaderView::section {
            background: rgba(255, 255, 255, 0.06);
            color: rgba(180, 200, 230, 0.85);
            padding: 10px;
            border: none;
            border-bottom: 1px solid rgba(255, 255, 255, 0.1);
            font-weight: 700;
        }
        QLineEdit, QComboBox, QDateEdit {
            background: rgba(0, 0, 0, 0.25);
            color: #e8eef7;
            border: 1px solid rgba(255, 255, 255, 0.14);
            border-radius: 10px;
            padding: 8px 10px;
        }
        QLineEdit:focus, QComboBox:focus, QDateEdit:focus {
            border: 1px solid rgba(125, 211, 252, 0.7);
        }
    )");

    auto *central = new QWidget(this);
    auto *root = new QHBoxLayout(central);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // Sidebar navigation
    auto *sidebar = new QFrame(central);
    sidebar->setFixedWidth(220);
    sidebar->setObjectName("sidebar");

    auto *sideLayout = new QVBoxLayout(sidebar);
    sideLayout->setContentsMargins(12, 20, 12, 12);

    auto *brand = new QLabel("HOSTEL\nSYSTEM", sidebar);
    QFont bf = brand->font();
    bf.setBold(true);
    bf.setPointSize(14);
    brand->setFont(bf);
    brand->setStyleSheet("color: white;");
    sideLayout->addWidget(brand);
    sideLayout->addSpacing(12);

    const User &u = Session::instance().user();
    userLabel_ = new QLabel(
        QStringLiteral("%1\n(%2)")
            .arg(u.username(), userRoleToString(u.role())),
        sidebar);
    userLabel_->setStyleSheet("color: #a8c0d8; font-size: 12px;");
    sideLayout->addWidget(userLabel_);
    sideLayout->addSpacing(16);

    navList_ = new QListWidget(sidebar);
    // styled via window stylesheet
    navList_->setFocusPolicy(Qt::NoFocus);

    // Role-aware menu
    if (Session::instance().isAdmin() || Session::instance().isWarden()) {
        navList_->addItem("Dashboard");
        navList_->addItem("Students");
        navList_->addItem("Rooms");
        navList_->addItem("Allocations");
        navList_->addItem("Payments");
        navList_->addItem("Complaints");
        navList_->addItem("Visitors");
        navList_->addItem("Leave Requests");
        navList_->addItem("Reports");
    } else {
        navList_->addItem("My Profile");
        navList_->addItem("My Room");
        navList_->addItem("My Payments");
        navList_->addItem("My Complaints");
        navList_->addItem("My Leave");
    }
    sideLayout->addWidget(navList_, 1);

    auto *logoutBtn = new QPushButton("Logout", sidebar);
    logoutBtn->setStyleSheet("QPushButton { background: rgba(220, 60, 60, 0.35); color: #fecaca; border: 1px solid rgba(248, 113, 113, 0.4); border-radius: 12px; padding: 10px; } QPushButton:hover { background: rgba(239, 68, 68, 0.5); }");
    sideLayout->addWidget(logoutBtn);

    // Content stack
    stack_ = new QStackedWidget(central);

    if (Session::instance().isAdmin() || Session::instance().isWarden()) {
        stack_->addWidget(buildPlaceholderPage(
            "Dashboard",
            "Welcome. Use the menu to manage students, rooms, allocations, payments, "
            "complaints, visitors and leave requests."));
        stack_->addWidget(buildStudentsPage());
        stack_->addWidget(buildRoomsPage());
        stack_->addWidget(buildAllocationsPage());
        stack_->addWidget(buildPaymentsPage());
        stack_->addWidget(buildComplaintsPage());
        stack_->addWidget(buildVisitorsPage());
        stack_->addWidget(buildLeaveRequestsPage());
        stack_->addWidget(buildReportsPage());
    } else {
        stack_->addWidget(buildPlaceholderPage("My Profile", "Your student profile details."));
        stack_->addWidget(buildPlaceholderPage("My Room", "Current room allocation."));
        stack_->addWidget(buildPlaceholderPage("My Payments", "Payment history and outstanding dues."));
        stack_->addWidget(buildPlaceholderPage("My Complaints", "Submit and track complaints."));
        stack_->addWidget(buildPlaceholderPage("My Leave", "Apply for leave and view status."));
    }

    root->addWidget(sidebar);
    root->addWidget(stack_, 1);
    setCentralWidget(central);

    connect(navList_, &QListWidget::currentRowChanged, this, &MainWindow::onNavChanged);
    connect(logoutBtn, &QPushButton::clicked, this, &MainWindow::doLogout);
    navList_->setCurrentRow(0);
}

void MainWindow::onNavChanged(int index)
{
    if (index >= 0 && index < stack_->count()) {
        stack_->setCurrentIndex(index);
    }
}

void MainWindow::doLogout()
{
    emit logoutRequested();
}


QWidget *MainWindow::buildDataTablePage(
    const QString &title,
    const QStringList &headers,
    const std::function<QList<QStringList>(DatabaseManager &, QString *)> &loader)
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(28, 24, 28, 24);
    auto *heading = new QLabel(title, page);
    QFont font = heading->font();
    font.setPointSize(18);
    font.setBold(true);
    heading->setFont(font);
    layout->addWidget(heading);

    auto *toolbar = new QHBoxLayout;
    auto *search = new QLineEdit(page);
    search->setPlaceholderText(QStringLiteral("Search visible records…"));
    auto *refresh = new QPushButton(QStringLiteral("Refresh"), page);
    auto *exportButton = new QPushButton(QStringLiteral("Export CSV"), page);
    auto *pdfButton = new QPushButton(QStringLiteral("Export PDF"), page);
    toolbar->addWidget(search, 1);
    toolbar->addWidget(refresh);
    toolbar->addWidget(exportButton);
    toolbar->addWidget(pdfButton);
    layout->addLayout(toolbar);

    auto *status = new QLabel(page);
    status->setWordWrap(true);
    layout->addWidget(status);
    auto *table = new QTableWidget(page);
    table->setColumnCount(headers.size());
    table->setHorizontalHeaderLabels(headers);
    table->setAlternatingRowColors(true);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    table->horizontalHeader()->setStretchLastSection(true);
    layout->addWidget(table, 1);

    auto reload = [this, loader, table, status, headers, page]() {
        table->setEnabled(false);
        status->setText(QStringLiteral("Loading records in background…"));
        table->setRowCount(0);
        runDatabaseTask<QList<QStringList>>(db_.config(), page,
            [loader](DatabaseManager &workerDb, QString *error) {
                return loader(workerDb, error);
            },
            [table, status, headers](QList<QStringList> records, const QString &error) {
                table->setEnabled(true);
                if (!error.isEmpty()) {
                    status->setText(QStringLiteral("Could not load records: %1").arg(error));
                    return;
                }
                table->setRowCount(0);
                for (const QStringList &values : records) {
                    const int row = table->rowCount();
                    table->insertRow(row);
                    for (int col = 0; col < headers.size(); ++col) {
                        const QString value = col < values.size() ? values.at(col) : QString();
                        auto *item = new QTableWidgetItem(value);
                        item->setData(Qt::UserRole, value);
                        table->setItem(row, col, item);
                    }
                }
                status->setText(QStringLiteral("%1 record(s) loaded.").arg(records.size()));
            });
    };
    connect(refresh, &QPushButton::clicked, page, reload);
    connect(search, &QLineEdit::textChanged, page, [table](const QString &text) {
        const QString needle = text.trimmed();
        for (int row = 0; row < table->rowCount(); ++row) {
            bool match = needle.isEmpty();
            for (int col = 0; !match && col < table->columnCount(); ++col) {
                const auto *item = table->item(row, col);
                match = item && item->text().contains(needle, Qt::CaseInsensitive);
            }
            table->setRowHidden(row, !match);
        }
    });
    connect(pdfButton, &QPushButton::clicked, page, [table, headers, status, title]() {
        const QString suggested = title.toLower().replace(
            QRegularExpression(QStringLiteral("[^a-z0-9]+")), QStringLiteral("_")) + QStringLiteral(".pdf");
        const QString path = QFileDialog::getSaveFileName(
            table, QStringLiteral("Export %1 as PDF").arg(title), suggested,
            QStringLiteral("PDF files (*.pdf)"));
        if (path.isEmpty())
            return;

        QString html = QStringLiteral(
            "<html><head><meta charset='utf-8'><style>"
            "body{font-family:Arial,sans-serif;font-size:9pt;color:#172033;}"
            "h1{font-size:18pt;color:#12345a;}p{color:#526176;}"
            "table{border-collapse:collapse;width:100%;}"
            "th{background:#dce8f5;color:#12345a;}"
            "th,td{border:1px solid #aab7c8;padding:5px;text-align:left;vertical-align:top;}"
            "tr:nth-child(even){background:#f5f8fc;}"
            "</style></head><body><h1>%1</h1><p>Generated: %2</p><table><thead><tr>")
            .arg(title.toHtmlEscaped(), QDateTime::currentDateTime().toString(Qt::ISODate).toHtmlEscaped());
        for (const QString &header : headers)
            html += QStringLiteral("<th>%1</th>").arg(header.toHtmlEscaped());
        html += QStringLiteral("</tr></thead><tbody>");
        int exportedRows = 0;
        for (int row = 0; row < table->rowCount(); ++row) {
            if (table->isRowHidden(row))
                continue;
            html += QStringLiteral("<tr>");
            for (int col = 0; col < table->columnCount(); ++col) {
                const auto *item = table->item(row, col);
                html += QStringLiteral("<td>%1</td>").arg(
                    (item ? item->text() : QString()).toHtmlEscaped());
            }
            html += QStringLiteral("</tr>");
            ++exportedRows;
        }
        html += QStringLiteral("</tbody></table><p>%1 record(s)</p></body></html>").arg(exportedRows);

        QPrinter printer(QPrinter::HighResolution);
        printer.setOutputFormat(QPrinter::PdfFormat);
        printer.setOutputFileName(path);
        printer.setPageOrientation(QPageLayout::Landscape);
        QTextDocument document;
        document.setHtml(html);
        document.print(&printer);
        status->setText(QStringLiteral("PDF report exported (%1 record(s)).").arg(exportedRows));
    });

    connect(exportButton, &QPushButton::clicked, page, [table, headers, status, title]() {
        const QString path = QFileDialog::getSaveFileName(
            table, QStringLiteral("Export %1").arg(title),
            title.toLower().replace(QRegularExpression(QStringLiteral("[^a-z0-9]+")), QStringLiteral("_")) + QStringLiteral(".csv"),
            QStringLiteral("CSV files (*.csv)"));
        if (path.isEmpty())
            return;
        QSaveFile file(path);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            status->setText(QStringLiteral("Export failed: %1").arg(file.errorString()));
            return;
        }
        QTextStream out(&file);
        out.setEncoding(QStringConverter::Utf8);
        auto csv = [](QString value) {
            // Prefix formula-like cells to prevent spreadsheet formula injection.
            if (!value.isEmpty() && QStringLiteral("=+-@").contains(value.at(0)))
                value.prepend(QLatin1Char('\''));
            value.replace(QLatin1Char('"'), QStringLiteral("\"\""));
            return QStringLiteral("\"%1\"").arg(value);
        };
        QStringList headerCells;
        for (const QString &header : headers)
            headerCells << csv(header);
        out << headerCells.join(QLatin1Char(',')) << QLatin1Char('\n');
        for (int row = 0; row < table->rowCount(); ++row) {
            if (table->isRowHidden(row))
                continue;
            QStringList cells;
            for (int col = 0; col < table->columnCount(); ++col) {
                const auto *item = table->item(row, col);
                cells << csv(item ? item->text() : QString());
            }
            out << cells.join(QLatin1Char(',')) << QLatin1Char('\n');
        }
        if (!file.commit()) {
            status->setText(QStringLiteral("Export failed: %1").arg(file.errorString()));
            return;
        }
        status->setText(QStringLiteral("CSV exported successfully."));
    });
    reload();
    return page;
}

QWidget *MainWindow::buildPaymentsPage()
{
    auto *page = buildDataTablePage(QStringLiteral("Payments"),
        {QStringLiteral("Payment ID"), QStringLiteral("Student"), QStringLiteral("USN"),
         QStringLiteral("Amount"), QStringLiteral("Date"), QStringLiteral("Method"),
         QStringLiteral("Type"), QStringLiteral("Status"), QStringLiteral("Reference")},
        [](DatabaseManager &workerDb, QString *error) {
            PaymentService service(workerDb);
            QList<QStringList> rows;
            for (const Payment &p : service.listAll(error)) {
                rows << QStringList{QString::number(p.id()), p.studentName(), p.studentUsn(),
                    QString::number(p.amount(), 'f', 2), p.paymentDate().toString(Qt::ISODate),
                    paymentMethodToString(p.paymentMethod()), p.paymentType(),
                    paymentStatusToString(p.status()), p.transactionReference()};
            }
            return rows;
        });
    auto *layout = qobject_cast<QVBoxLayout *>(page->layout());
    auto *record = new QPushButton(QStringLiteral("Record Payment"), page);
    if (layout) layout->insertWidget(2, record);
    connect(record, &QPushButton::clicked, page, [this, page, record]() {
        bool ok = false;
        const qint64 studentId = QInputDialog::getInt(page, QStringLiteral("Record Payment"),
            QStringLiteral("Student ID:"), 1, 1, std::numeric_limits<int>::max(), 1, &ok);
        if (!ok) return;
        const double amount = QInputDialog::getDouble(page, QStringLiteral("Record Payment"),
            QStringLiteral("Amount:"), 0.0, 0.01, 100000000.0, 2, &ok);
        if (!ok) return;
        const QStringList methods{QStringLiteral("CASH"), QStringLiteral("UPI"), QStringLiteral("CARD"), QStringLiteral("BANK_TRANSFER"), QStringLiteral("OTHER")};
        const QString method = QInputDialog::getItem(page, QStringLiteral("Record Payment"), QStringLiteral("Method:"), methods, 0, false, &ok);
        if (!ok) return;
        const QString type = QInputDialog::getText(page, QStringLiteral("Record Payment"), QStringLiteral("Payment type (e.g. HOSTEL_FEE):"), QLineEdit::Normal, QStringLiteral("HOSTEL_FEE"), &ok).trimmed();
        if (!ok || type.isEmpty()) return;
        const QString reference = QInputDialog::getText(page, QStringLiteral("Record Payment"), QStringLiteral("Transaction reference (optional):"), QLineEdit::Normal, QString(), &ok);
        if (!ok) return;
        record->setEnabled(false);
        runDatabaseTask<bool>(db_.config(), page,
            [studentId, amount, method, type, reference](DatabaseManager &workerDb, QString *error) {
                PaymentService service(workerDb);
                return service.recordPayment(studentId, amount, method, type, reference, QString(), error);
            },
            [page, record](bool success, const QString &error) {
                record->setEnabled(true);
                if (!success) QMessageBox::warning(page, QStringLiteral("Payment not recorded"), error.isEmpty() ? QStringLiteral("The payment could not be recorded.") : error);
                else {
                    QMessageBox::information(page, QStringLiteral("Payment recorded"), QStringLiteral("Payment was recorded successfully."));
                    for (auto *button : page->findChildren<QPushButton *>()) if (button->text() == QStringLiteral("Refresh")) { button->click(); break; }
                }
            });
    });
    return page;
}

QWidget *MainWindow::buildComplaintsPage()
{
    auto *page = buildDataTablePage(QStringLiteral("Complaints"),
        {QStringLiteral("ID"), QStringLiteral("Student"), QStringLiteral("USN"),
         QStringLiteral("Category"), QStringLiteral("Priority"), QStringLiteral("Status"),
         QStringLiteral("Date"), QStringLiteral("Description")},
        [](DatabaseManager &workerDb, QString *error) {
            ComplaintService service(workerDb);
            QList<QStringList> rows;
            for (const Complaint &c : service.listAll(error)) {
                rows << QStringList{QString::number(c.id()), c.studentName(), c.studentUsn(),
                    complaintCategoryToString(c.category()), complaintPriorityToString(c.priority()),
                    complaintStatusToString(c.status()), c.complaintDate().toString(Qt::ISODate),
                    c.description()};
            }
            return rows;
        });
    auto *table = page->findChild<QTableWidget *>();
    auto *layout = qobject_cast<QVBoxLayout *>(page->layout());
    auto *update = new QPushButton(QStringLiteral("Update Selected Complaint"), page);
    if (layout) layout->insertWidget(2, update);
    connect(update, &QPushButton::clicked, page, [this, page, table, update]() {
        if (!table || !table->currentItem()) { QMessageBox::information(page, QStringLiteral("Select a complaint"), QStringLiteral("Select a complaint row first.")); return; }
        const int row = table->currentRow();
        bool ok = false;
        const QStringList statuses{QStringLiteral("SUBMITTED"), QStringLiteral("IN_PROGRESS"), QStringLiteral("RESOLVED"), QStringLiteral("REJECTED")};
        const QString status = QInputDialog::getItem(page, QStringLiteral("Update Complaint"), QStringLiteral("New status:"), statuses, 0, false, &ok);
        if (!ok) return;
        const QString comment = QInputDialog::getText(page, QStringLiteral("Update Complaint"), QStringLiteral("Resolution / staff note:"), QLineEdit::Normal, QString(), &ok);
        if (!ok) return;
        const qint64 complaintId = table->item(row, 0)->text().toLongLong();
        update->setEnabled(false);
        runDatabaseTask<bool>(db_.config(), page,
            [complaintId, status, comment](DatabaseManager &workerDb, QString *error) {
                ComplaintService service(workerDb);
                return service.updateStatus(complaintId, status, comment, error);
            },
            [page, update](bool success, const QString &error) {
                update->setEnabled(true);
                if (!success) QMessageBox::warning(page, QStringLiteral("Update failed"), error.isEmpty() ? QStringLiteral("Could not update complaint.") : error);
                else for (auto *button : page->findChildren<QPushButton *>()) if (button->text() == QStringLiteral("Refresh")) { button->click(); break; }
            });
    });
    return page;
}

QWidget *MainWindow::buildVisitorsPage()
{
    auto *page = buildDataTablePage(QStringLiteral("Visitors Currently Inside"),
        {QStringLiteral("Entry ID"), QStringLiteral("Visitor"), QStringLiteral("Phone"),
         QStringLiteral("Student ID"), QStringLiteral("Purpose"), QStringLiteral("Entry Time"),
         QStringLiteral("Status")},
        [](DatabaseManager &workerDb, QString *error) {
            VisitorService service(workerDb);
            QList<QStringList> rows;
            for (const VisitorEntry &v : service.listCurrentlyInside(error)) {
                rows << QStringList{QString::number(v.id()), v.visitorName(), v.visitorPhone(),
                    QString::number(v.studentId()), v.purpose(), v.entryTime().toString(Qt::ISODate),
                    visitorEntryStatusToString(v.status())};
            }
            return rows;
        });
    auto *table = page->findChild<QTableWidget *>();
    auto *layout = qobject_cast<QVBoxLayout *>(page->layout());
    auto *checkOut = new QPushButton(QStringLiteral("Record Exit"), page);
    auto *checkIn = new QPushButton(QStringLiteral("Register Visitor"), page);
    auto *actions = new QHBoxLayout;
    actions->addWidget(checkIn); actions->addWidget(checkOut); actions->addStretch(1);
    if (layout) layout->insertLayout(2, actions);
    connect(checkOut, &QPushButton::clicked, page, [this, page, table, checkOut]() {
        if (!table || !table->currentItem()) { QMessageBox::information(page, QStringLiteral("Select visitor"), QStringLiteral("Select a visitor row first.")); return; }
        const qint64 entryId = table->item(table->currentRow(), 0)->text().toLongLong();
        checkOut->setEnabled(false);
        runDatabaseTask<bool>(db_.config(), page,
            [entryId](DatabaseManager &workerDb, QString *error) {
                VisitorService service(workerDb);
                return service.recordExit(entryId, error);
            },
            [page, checkOut](bool success, const QString &error) {
                checkOut->setEnabled(true);
                if (!success) QMessageBox::warning(page, QStringLiteral("Exit failed"), error.isEmpty() ? QStringLiteral("Could not record visitor exit.") : error);
                else for (auto *button : page->findChildren<QPushButton *>()) if (button->text() == QStringLiteral("Refresh")) { button->click(); break; }
            });
    });
    connect(checkIn, &QPushButton::clicked, page, [this, page, checkIn]() {
        bool ok = false;
        const QString name = QInputDialog::getText(page, QStringLiteral("Register Visitor"), QStringLiteral("Visitor name:"), QLineEdit::Normal, QString(), &ok).trimmed();
        if (!ok || name.isEmpty()) return;
        const QString phone = QInputDialog::getText(page, QStringLiteral("Register Visitor"), QStringLiteral("Phone:"), QLineEdit::Normal, QString(), &ok).trimmed();
        if (!ok) return;
        const qint64 studentId = QInputDialog::getInt(page, QStringLiteral("Register Visitor"), QStringLiteral("Student ID:"), 1, 1, std::numeric_limits<int>::max(), 1, &ok);
        if (!ok) return;
        const QString purpose = QInputDialog::getText(page, QStringLiteral("Register Visitor"), QStringLiteral("Purpose:"), QLineEdit::Normal, QString(), &ok).trimmed();
        if (!ok || purpose.isEmpty()) return;
        checkIn->setEnabled(false);
        runDatabaseTask<bool>(db_.config(), page,
            [name, phone, studentId, purpose](DatabaseManager &workerDb, QString *error) {
                VisitorService service(workerDb);
                return service.registerVisit(name, phone, studentId, QString(), purpose, QString(), error);
            },
            [page, checkIn](bool success, const QString &error) {
                checkIn->setEnabled(true);
                if (!success) QMessageBox::warning(page, QStringLiteral("Registration failed"), error.isEmpty() ? QStringLiteral("Could not register visitor.") : error);
                else for (auto *button : page->findChildren<QPushButton *>()) if (button->text() == QStringLiteral("Refresh")) { button->click(); break; }
            });
    });
    return page;
}

QWidget *MainWindow::buildLeaveRequestsPage()
{
    auto *page = buildDataTablePage(QStringLiteral("Leave Requests"),
        {QStringLiteral("ID"), QStringLiteral("Student"), QStringLiteral("USN"),
         QStringLiteral("From"), QStringLiteral("To"), QStringLiteral("Status"),
         QStringLiteral("Applied"), QStringLiteral("Reason")},
        [](DatabaseManager &workerDb, QString *error) {
            LeaveService service(workerDb);
            QList<QStringList> rows;
            for (const LeaveRequest &r : service.listAll(error)) {
                rows << QStringList{QString::number(r.id()), r.studentName(), r.studentUsn(),
                    r.fromDate().toString(Qt::ISODate), r.toDate().toString(Qt::ISODate),
                    leaveStatusToString(r.status()), r.appliedAt().toString(Qt::ISODate),
                    r.reason()};
            }
            return rows;
        });
    auto *table = page->findChild<QTableWidget *>();
    auto *layout = qobject_cast<QVBoxLayout *>(page->layout());
    auto *approve = new QPushButton(QStringLiteral("Approve Selected"), page);
    auto *reject = new QPushButton(QStringLiteral("Reject Selected"), page);
    auto *actions = new QHBoxLayout;
    actions->addWidget(approve); actions->addWidget(reject); actions->addStretch(1);
    if (layout) layout->insertLayout(2, actions);
    auto review = [this, page, table, approve, reject](bool approveRequest) {
        if (!table || !table->currentItem()) { QMessageBox::information(page, QStringLiteral("Select request"), QStringLiteral("Select a leave request row first.")); return; }
        bool ok = false;
        const QString comment = QInputDialog::getText(page, QStringLiteral("Review Leave Request"), QStringLiteral("Comment (optional):"), QLineEdit::Normal, QString(), &ok);
        if (!ok) return;
        const qint64 id = table->item(table->currentRow(), 0)->text().toLongLong();
        approve->setEnabled(false); reject->setEnabled(false);
        runDatabaseTask<bool>(db_.config(), page,
            [id, comment, approveRequest](DatabaseManager &workerDb, QString *error) {
                LeaveService service(workerDb);
                return approveRequest ? service.approve(id, comment, error) : service.reject(id, comment, error);
            },
            [page, approve, reject](bool success, const QString &error) {
                approve->setEnabled(true); reject->setEnabled(true);
                if (!success) QMessageBox::warning(page, QStringLiteral("Review failed"), error.isEmpty() ? QStringLiteral("Could not review leave request.") : error);
                else for (auto *button : page->findChildren<QPushButton *>()) if (button->text() == QStringLiteral("Refresh")) { button->click(); break; }
            });
    };
    connect(approve, &QPushButton::clicked, page, [review]() { review(true); });
    connect(reject, &QPushButton::clicked, page, [review]() { review(false); });
    return page;
}

QWidget *MainWindow::buildReportsPage()
{
    return buildDataTablePage(QStringLiteral("Occupancy & Fee Report"),
        {QStringLiteral("Room ID"), QStringLiteral("Block"), QStringLiteral("Room"),
         QStringLiteral("Capacity"), QStringLiteral("Occupied"), QStringLiteral("Occupancy %"),
         QStringLiteral("Monthly Fee")},
        [](DatabaseManager &workerDb, QString *error) {
            RoomService service(workerDb);
            QList<QStringList> rows;
            const auto rooms = service.listRooms(false, error);
            for (const Room &r : rooms) {
                const double occupancy = r.capacity() > 0
                    ? (100.0 * static_cast<double>(r.occupiedBeds()) / r.capacity()) : 0.0;
                rows << QStringList{QString::number(r.id()), r.blockName(), r.roomNumber(),
                    QString::number(r.capacity()), QString::number(r.occupiedBeds()),
                    QString::number(occupancy, 'f', 1), QString::number(r.monthlyFee(), 'f', 2)};
            }
            return rows;
        });
}

QWidget *MainWindow::buildPlaceholderPage(const QString &title, const QString &description)
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(32, 28, 32, 28);
    auto *h = new QLabel(title, page);
    QFont f = h->font();
    f.setBold(true);
    f.setPointSize(18);
    h->setFont(f);
    auto *d = new QLabel(description, page);
    d->setWordWrap(true);
    d->setStyleSheet("color: #555;");
    layout->addWidget(h);
    layout->addWidget(d);
    layout->addStretch();
    return page;
}

QWidget *MainWindow::buildStudentsPage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(24, 20, 24, 20);

    auto *header = new QHBoxLayout;
    auto *title = new QLabel("Students", page);
    QFont tf = title->font();
    tf.setBold(true);
    tf.setPointSize(16);
    title->setFont(tf);
    header->addWidget(title);
    header->addStretch();

    auto *searchEdit = new QLineEdit(page);
    searchEdit->setPlaceholderText("Search name, USN, department...");
    searchEdit->setFixedWidth(240);
    header->addWidget(searchEdit);

    auto *refreshBtn = new QPushButton("Refresh", page);
    auto *addBtn = new QPushButton("Add Student", page);
    header->addWidget(refreshBtn);
    header->addWidget(addBtn);
    layout->addLayout(header);

    auto *table = new QTableWidget(page);
    table->setColumnCount(7);
    table->setHorizontalHeaderLabels(
        {"ID", "Name", "USN", "Department", "Phone", "Status", "Admission"});
    table->horizontalHeader()->setStretchLastSection(true);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setAlternatingRowColors(true);
    layout->addWidget(table);

    auto loadStudents = [this, table](const QString &query = QString()) {
        table->setEnabled(false);
        runDatabaseTask<QList<QStringList>>(db_.config(), table,
            [query](DatabaseManager &workerDb, QString *err) {
                StudentService service(workerDb);
                QList<QStringList> rows;
                const auto list = query.trimmed().isEmpty()
                    ? service.listStudents(false, err) : service.searchStudents(query, err);
                for (const auto &student : list) {
                    rows << QStringList{QString::number(student.id()), student.fullName(), student.usn(),
                        student.department(), student.phone(), studentStatusToString(student.status()),
                        student.admissionDate().toString(Qt::ISODate)};
                }
                return rows;
            },
            [this, table](QList<QStringList> rows, const QString &error) {
                table->setEnabled(true);
                if (!error.isEmpty()) { QMessageBox::warning(this, QStringLiteral("Students"), error); return; }
                table->setRowCount(rows.size());
                for (int row = 0; row < rows.size(); ++row)
                    for (int col = 0; col < rows.at(row).size(); ++col)
                        table->setItem(row, col, new QTableWidgetItem(rows.at(row).at(col)));
                table->resizeColumnsToContents();
            });
    };

    connect(refreshBtn, &QPushButton::clicked, this, [loadStudents]() { loadStudents(); });
    connect(searchEdit, &QLineEdit::returnPressed, this, [loadStudents, searchEdit]() {
        loadStudents(searchEdit->text());
    });

    connect(addBtn, &QPushButton::clicked, this, [this, page, addBtn, loadStudents]() {
        // Simple add dialog
        QDialog dlg(this);
        dlg.setWindowTitle("Add Student");
        dlg.resize(420, 380);
        auto *form = new QFormLayout(&dlg);
        auto *name = new QLineEdit;
        auto *usn = new QLineEdit;
        auto *phone = new QLineEdit;
        auto *dept = new QLineEdit;
        auto *adm = new QDateEdit(QDate::currentDate());
        adm->setCalendarPopup(true);
        form->addRow("Full name *", name);
        form->addRow("USN *", usn);
        form->addRow("Phone *", phone);
        form->addRow("Department *", dept);
        form->addRow("Admission date *", adm);
        auto *btns = new QHBoxLayout;
        auto *ok = new QPushButton("Save");
        auto *cancel = new QPushButton("Cancel");
        btns->addStretch();
        btns->addWidget(cancel);
        btns->addWidget(ok);
        form->addRow(btns);
        connect(cancel, &QPushButton::clicked, &dlg, &QDialog::reject);
        connect(ok, &QPushButton::clicked, &dlg, &QDialog::accept);
        if (dlg.exec() != QDialog::Accepted) return;

        Student s;
        s.setFullName(name->text());
        s.setUsn(usn->text());
        s.setPhone(phone->text());
        s.setDepartment(dept->text());
        s.setAdmissionDate(adm->date());
        s.setStatus(StudentStatus::Active);

        addBtn->setEnabled(false);
        runDatabaseTask<bool>(db_.config(), page,
            [student = s](DatabaseManager &workerDb, QString *err) mutable {
                StudentService service(workerDb);
                return service.createStudent(student, err);
            },
            [this, page, addBtn, loadStudents](bool success, const QString &error) {
                addBtn->setEnabled(true);
                if (!success) { QMessageBox::critical(page, QStringLiteral("Add Student"), error); return; }
                QMessageBox::information(page, QStringLiteral("Add Student"), QStringLiteral("Student created successfully."));
                loadStudents();
            });
    });

    loadStudents();
    return page;
}

QWidget *MainWindow::buildRoomsPage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(24, 20, 24, 20);

    auto *header = new QHBoxLayout;
    auto *title = new QLabel("Rooms", page);
    QFont tf = title->font();
    tf.setBold(true);
    tf.setPointSize(16);
    title->setFont(tf);
    header->addWidget(title);
    header->addStretch();
    auto *refreshBtn = new QPushButton("Refresh", page);
    auto *addBtn = new QPushButton("Add Room", page);
    header->addWidget(refreshBtn);
    header->addWidget(addBtn);
    layout->addLayout(header);

    auto *table = new QTableWidget(page);
    table->setColumnCount(8);
    table->setHorizontalHeaderLabels(
        {"ID", "Block", "Number", "Type", "Capacity", "Occupied", "Fee", "Status"});
    table->horizontalHeader()->setStretchLastSection(true);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setAlternatingRowColors(true);
    layout->addWidget(table);

    auto loadRooms = [this, table]() {
        table->setEnabled(false);
        runDatabaseTask<QList<QStringList>>(db_.config(), table,
            [](DatabaseManager &workerDb, QString *err) {
                RoomService service(workerDb);
                QList<QStringList> rows;
                const auto list = service.listRooms(true, err);
                for (const auto &room : list)
                    rows << QStringList{QString::number(room.id()), room.blockName(), room.roomNumber(),
                        roomTypeToString(room.roomType()), QString::number(room.capacity()),
                        QString::number(room.occupiedBeds()), QString::number(room.monthlyFee(), 'f', 2),
                        roomStatusToString(room.status())};
                return rows;
            },
            [this, table](QList<QStringList> rows, const QString &error) {
                table->setEnabled(true);
                if (!error.isEmpty()) { QMessageBox::warning(this, QStringLiteral("Rooms"), error); return; }
                table->setRowCount(rows.size());
                for (int row = 0; row < rows.size(); ++row)
                    for (int col = 0; col < rows.at(row).size(); ++col)
                        table->setItem(row, col, new QTableWidgetItem(rows.at(row).at(col)));
                table->resizeColumnsToContents();
            });
    };

    connect(refreshBtn, &QPushButton::clicked, this, [loadRooms]() { loadRooms(); });
    connect(addBtn, &QPushButton::clicked, this, [this, page, addBtn, loadRooms]() {
        QDialog dlg(this);
        dlg.setWindowTitle("Add Room");
        auto *form = new QFormLayout(&dlg);
        auto *block = new QLineEdit;
        auto *number = new QLineEdit;
        auto *type = new QComboBox;
        type->addItems({"SINGLE", "DOUBLE", "TRIPLE", "FOUR_SHARING"});
        auto *cap = new QLineEdit("2");
        auto *fee = new QLineEdit("3500");
        form->addRow("Block *", block);
        form->addRow("Room number *", number);
        form->addRow("Type", type);
        form->addRow("Capacity *", cap);
        form->addRow("Monthly fee", fee);
        auto *ok = new QPushButton("Save");
        form->addRow(ok);
        connect(ok, &QPushButton::clicked, &dlg, &QDialog::accept);
        if (dlg.exec() != QDialog::Accepted) return;

        Room r;
        r.setBlockName(block->text());
        r.setRoomNumber(number->text());
        r.setRoomType(roomTypeFromString(type->currentText()).value_or(RoomType::Double));
        r.setCapacity(cap->text().toInt());
        r.setMonthlyFee(fee->text().toDouble());
        r.setStatus(RoomStatus::Available);
        r.setActive(true);

        addBtn->setEnabled(false);
        runDatabaseTask<bool>(db_.config(), page,
            [room = r](DatabaseManager &workerDb, QString *err) mutable {
                RoomService service(workerDb);
                return service.createRoom(room, err);
            },
            [page, addBtn, loadRooms](bool success, const QString &error) {
                addBtn->setEnabled(true);
                if (!success) { QMessageBox::critical(page, QStringLiteral("Add Room"), error); return; }
                QMessageBox::information(page, QStringLiteral("Add Room"), QStringLiteral("Room created."));
                loadRooms();
            });
    });

    loadRooms();
    return page;
}

QWidget *MainWindow::buildAllocationsPage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(24, 20, 24, 20);

    auto *header = new QHBoxLayout;
    auto *title = new QLabel("Active Allocations", page);
    QFont tf = title->font();
    tf.setBold(true);
    tf.setPointSize(16);
    title->setFont(tf);
    header->addWidget(title);
    header->addStretch();
    auto *refreshBtn = new QPushButton("Refresh", page);
    auto *allocBtn = new QPushButton("Allocate Room", page);
    auto *vacateBtn = new QPushButton("Vacate", page);
    header->addWidget(refreshBtn);
    header->addWidget(allocBtn);
    header->addWidget(vacateBtn);
    layout->addLayout(header);

    auto *table = new QTableWidget(page);
    table->setColumnCount(6);
    table->setHorizontalHeaderLabels(
        {"Alloc ID", "Student", "USN", "Room", "Date", "Student ID"});
    table->horizontalHeader()->setStretchLastSection(true);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setAlternatingRowColors(true);
    layout->addWidget(table);

    auto loadAlloc = [this, table]() {
        table->setEnabled(false);
        runDatabaseTask<QList<QStringList>>(db_.config(), table,
            [](DatabaseManager &workerDb, QString *err) {
                AllocationService service(workerDb);
                QList<QStringList> rows;
                const auto list = service.listActiveAllocations(err);
                for (const auto &allocation : list)
                    rows << QStringList{QString::number(allocation.id()), allocation.studentName(),
                        allocation.studentUsn(), allocation.roomDisplay(),
                        allocation.allocationDate().toString(Qt::ISODate),
                        QString::number(allocation.studentId())};
                return rows;
            },
            [this, table](QList<QStringList> rows, const QString &error) {
                table->setEnabled(true);
                if (!error.isEmpty()) { QMessageBox::warning(this, QStringLiteral("Allocations"), error); return; }
                table->setRowCount(rows.size());
                for (int row = 0; row < rows.size(); ++row)
                    for (int col = 0; col < rows.at(row).size(); ++col)
                        table->setItem(row, col, new QTableWidgetItem(rows.at(row).at(col)));
                table->resizeColumnsToContents();
            });
    };

    connect(refreshBtn, &QPushButton::clicked, this, [loadAlloc]() { loadAlloc(); });

    connect(allocBtn, &QPushButton::clicked, this, [this, page, allocBtn, loadAlloc]() {
        bool ok = false;
        const qint64 studentId = QInputDialog::getInt(this, "Allocate Room", "Student ID:", 1, 1, 999999, 1, &ok);
        if (!ok) return;
        const qint64 roomId = QInputDialog::getInt(this, "Allocate Room", "Room ID:", 1, 1, 999999, 1, &ok);
        if (!ok) return;

        allocBtn->setEnabled(false);
        const QDate allocationDate = QDate::currentDate();
        runDatabaseTask<bool>(db_.config(), page,
            [studentId, roomId, allocationDate](DatabaseManager &workerDb, QString *err) {
                AllocationService service(workerDb);
                return service.allocateRoom(studentId, roomId, allocationDate, QString(), err);
            },
            [page, allocBtn, loadAlloc](bool success, const QString &error) {
                allocBtn->setEnabled(true);
                if (!success) { QMessageBox::critical(page, QStringLiteral("Allocate Room"), error); return; }
                QMessageBox::information(page, QStringLiteral("Allocate Room"), QStringLiteral("Room allocated successfully."));
                loadAlloc();
            });
    });

    connect(vacateBtn, &QPushButton::clicked, this, [this, page, table, vacateBtn, loadAlloc]() {
        const int row = table->currentRow();
        if (row < 0) {
            QMessageBox::information(this, "Vacate", "Select an allocation first.");
            return;
        }
        const qint64 studentId = table->item(row, 5)->text().toLongLong();
        if (QMessageBox::question(this, "Vacate", "Vacate this student's room?")
            != QMessageBox::Yes) {
            return;
        }
        vacateBtn->setEnabled(false);
        const QDate vacatedDate = QDate::currentDate();
        runDatabaseTask<bool>(db_.config(), page,
            [studentId, vacatedDate](DatabaseManager &workerDb, QString *err) {
                AllocationService service(workerDb);
                return service.vacateRoom(studentId, vacatedDate, err);
            },
            [page, vacateBtn, loadAlloc](bool success, const QString &error) {
                vacateBtn->setEnabled(true);
                if (!success) { QMessageBox::critical(page, QStringLiteral("Vacate"), error); return; }
                QMessageBox::information(page, QStringLiteral("Vacate"), QStringLiteral("Room vacated."));
                loadAlloc();
            });
    });

    loadAlloc();
    return page;
}
