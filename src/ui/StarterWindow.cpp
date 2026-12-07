#include "academic/StudyYear.h"
#include "database/RoomOccupancy.h"
#include "ui/StarterWindow.h"
#include "database/DatabaseConfig.h"
#include "database/DatabaseManager.h"
#include "database/Transaction.h"
#include "auth/AuthDialog.h"
#include "academic/AcademicCalculator.h"
#include "services/EmailService.h"
#include "models/AttendanceRecord.h"
#include "models/AcademicRecord.h"
#include "common/Session.h"
#include "common/Types.h"
#include <QColor>
#include <QBuffer>
#include <QImage>
#include <QPainter>
#include <QFont>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QFrame>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPainterPath>
#include <QPen>
#include <QRectF>
#include <QComboBox>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QScreen>
#include <QDateEdit>
#include <QMessageBox>
#include <QInputDialog>
#include <QPushButton>
#include <QProgressBar>
#include <QButtonGroup>
#include <QFrame>
#include <QTableWidget>
#include <QTabBar>
#include <QTabWidget>
#include <QStatusBar>
#include <QShortcut>
#include <QKeySequence>
#include <QVBoxLayout>
#include <QWidget>
#include <QApplication>
#include <QSettings>
#include <QClipboard>
#include <QMenu>
#include <QDate>
#include <QFileDialog>
#include <QFileInfo>
#include <QSaveFile>
#include <QFile>
#include <QDesktopServices>
#include <QUrl>
#include <QTextStream>
#include <QVariant>
#include <QRegularExpression>
#include "common/PersonValidation.h"
#include <QPaintEvent>
#include <QScrollArea>
#include <QTimer>
#include <QDateTimeEdit>
#include <QDateTime>
#include <QCheckBox>
#include <QTextEdit>
#include <QTextDocument>
#include <QPdfWriter>
#include <QPageSize>
#include <QPageLayout>
#include <QDir>
#include <QGroupBox>
#include <QSet>
#include <algorithm>
#include <map>
#include <tuple>
#include <stdexcept>
#include <memory>
#include <string>
#include <vector>
#include <functional>
#include <mysql/jdbc.h>

namespace {
std::string utf8(const QString &s) { const auto b=s.toUtf8(); return std::string(b.constData(), static_cast<size_t>(b.size())); }
QString qstr(const std::string &s) { return QString::fromUtf8(s.data(), static_cast<qsizetype>(s.size())); }
void styleTable(QTableWidget *t) {
    if (!t) return;
    t->setAlternatingRowColors(true);
    t->setSelectionBehavior(QAbstractItemView::SelectRows);
    t->setSelectionMode(QAbstractItemView::SingleSelection);
    t->setEditTriggers(QAbstractItemView::NoEditTriggers);
    t->setWordWrap(false);
    t->setTextElideMode(Qt::ElideRight);
    t->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
    t->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    t->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    t->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    t->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    t->horizontalHeader()->setStretchLastSection(true);
    // Interactive widths avoid one long value forcing the entire table wider
    // than the available window. Users can resize columns; overflow scrolls.
    t->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    t->horizontalHeader()->setMinimumSectionSize(72);
    t->horizontalHeader()->setDefaultSectionSize(120);
    t->verticalHeader()->setVisible(false);
}
QString sqlError(const sql::SQLException &e) {
    const QString detail = QString::fromUtf8(e.what()).trimmed();
    const int code = e.getErrorCode();
    QString message = QStringLiteral("Database operation failed.");
    if (code != 0)
        message += QStringLiteral(" MySQL error %1.").arg(code);
    if (!detail.isEmpty())
        message += QStringLiteral("\n\n%1").arg(detail);
    return message;
}
bool withDb(const std::function<void(sql::Connection&)> &fn, QString *error) {
    try {
        auto cfg = DatabaseConfig::load();
        DatabaseManager db(cfg);
        QString connectionError;
        if (!db.connect(&connectionError)) {
            if (error) *error = connectionError;
            return false;
        }
        fn(db.connection());
        if (error) error->clear();
        return true;
    } catch (const sql::SQLException &e) {
        if (error) *error = sqlError(e);
        return false;
    } catch (const std::exception &e) {
        // Preserve actionable validation messages such as a duplicate payment
        // reference instead of replacing them with a generic database error.
        if (error) {
            const QString detail = QString::fromUtf8(e.what()).trimmed();
            *error = detail.isEmpty()
                ? QStringLiteral("Database operation failed.")
                : detail;
        }
        return false;
    }
}

// Re-check the authoritative account record at each privileged UI boundary.
// Fail closed if the database is unavailable, the account was disabled, or its
// role changed after this window was opened. A changed role requires re-login.
bool currentAccountStillAuthorised(const UserSession &session, QString *reason) {
    if (!session.isValid()) {
        if (reason) *reason = QStringLiteral("Your session is invalid. Please sign in again.");
        return false;
    }
    bool accountValid = false;
    bool accountFound = false;
    QString currentRole;
    QString dbError;
    const bool queried = withDb([&](sql::Connection &connection) {
        std::unique_ptr<sql::PreparedStatement> statement(
            connection.prepareStatement("SELECT role, is_active FROM app_users WHERE user_id = ? LIMIT 1"));
        statement->setUInt64(1, static_cast<uint64_t>(session.userId));
        std::unique_ptr<sql::ResultSet> result(statement->executeQuery());
        if (result->next()) {
            accountFound = true;
            currentRole = QString::fromStdString(result->getString("role"));
            accountValid = result->getBoolean("is_active");
        }
    }, &dbError);
    if (!queried) {
        if (reason) *reason = QStringLiteral("Unable to verify your account right now. The operation was blocked; try again later.");
        return false;
    }
    if (!accountFound || !accountValid) {
        if (reason) *reason = QStringLiteral("Your account is no longer active. Please sign in again.");
        return false;
    }
    if (currentRole.compare(session.role, Qt::CaseInsensitive) != 0) {
        if (reason) *reason = QStringLiteral("Your account permissions changed. Please sign out and sign in again.");
        return false;
    }
    return true;
}
QLineEdit *lineEdit(QWidget *p, const QString &placeholder={}) { auto *e=new QLineEdit(p); e->setPlaceholderText(placeholder); return e; }
static bool g_isDarkMode = true;

QString darkThemeQss() {
  return QString::fromUtf8(R"THEME(
  QMainWindow, QWidget {
    background-color: #0b0f19;
    color: #f1f5f9;
    font-family: "Segoe UI", -apple-system, BlinkMacSystemFont, "Inter", "Arial", sans-serif;
    font-size: 9.5pt;
  }
  QWidget#appRoot {
    background: qlineargradient(x1:0, y1:0, x2:1, y2:1,
      stop:0 #090d16, stop:0.4 #0d1424, stop:0.8 #0b1120, stop:1 #0f172a);
  }
  QLabel {
    background: transparent;
    color: #94a3b8;
  }
  QLabel#appTitle {
    color: #ffffff;
    font-size: 15pt;
    font-weight: 800;
    letter-spacing: 0.5px;
  }
  QLabel#appSubtitle {
    color: #64748b;
    font-size: 8.5pt;
  }
  QLabel#dashboardHeading {
    color: #f8fafc;
    font-size: 20pt;
    font-weight: 800;
  }
  QFrame#topPanel {
    background: #111827;
    border: 1px solid rgba(255, 255, 255, 0.08);
    border-radius: 14px;
  }
  QFrame#sidebar {
    background: #111827;
    border: 1px solid rgba(255, 255, 255, 0.08);
    border-radius: 14px;
  }
  QLabel#connectionStatus {
    color: #4ade80;
    background: rgba(34, 197, 94, 0.12);
    border: 1px solid rgba(74, 222, 128, 0.3);
    border-radius: 16px;
    padding: 6px 14px;
    font-size: 8.5pt;
    font-weight: 600;
  }
  QLabel#connectionStatusError {
    color: #f87171;
    background: rgba(239, 68, 68, 0.12);
    border: 1px solid rgba(248, 113, 113, 0.3);
    border-radius: 16px;
    padding: 6px 14px;
    font-size: 8.5pt;
    font-weight: 600;
  }
  QTabWidget::pane {
    background: transparent;
    border: none;
  }
  QTabBar::tab {
    height: 0; width: 0; padding: 0; margin: 0; border: none;
  }

  /* PushButtons */
  QPushButton {
    background: rgba(255, 255, 255, 0.05);
    color: #cbd5e1;
    border: 1px solid rgba(255, 255, 255, 0.1);
    border-radius: 8px;
    padding: 8px 14px;
    min-height: 18px;
    font-weight: 600;
    font-size: 9pt;
  }
  QPushButton:hover {
    background: rgba(255, 255, 255, 0.1);
    border-color: rgba(255, 255, 255, 0.2);
    color: #ffffff;
  }
  QPushButton:pressed {
    background: rgba(255, 255, 255, 0.04);
  }
  QPushButton:disabled {
    color: #475569;
    background: rgba(255, 255, 255, 0.02);
    border-color: rgba(255, 255, 255, 0.05);
  }
  QPushButton#primaryAction {
    background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
      stop:0 #2563eb, stop:1 #3b82f6);
    color: #ffffff;
    border: 1px solid #3b82f6;
    font-weight: 700;
  }
  QPushButton#primaryAction:hover {
    background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
      stop:0 #1d4ed8, stop:1 #2563eb);
    border-color: #60a5fa;
  }
  QPushButton#secondaryAction {
    background: rgba(255, 255, 255, 0.06);
    color: #e2e8f0;
    border: 1px solid rgba(255, 255, 255, 0.12);
  }
  QPushButton#secondaryAction:hover {
    background: rgba(255, 255, 255, 0.12);
    border-color: rgba(255, 255, 255, 0.22);
    color: #ffffff;
  }
  QPushButton#dangerAction {
    background: rgba(239, 68, 68, 0.1);
    color: #fca5a5;
    border: 1px solid rgba(239, 68, 68, 0.3);
  }
  QPushButton#dangerAction:hover {
    background: rgba(239, 68, 68, 0.25);
    border-color: #ef4444;
    color: #ffffff;
  }
  QPushButton#ghostAction {
    background: transparent;
    color: #94a3b8;
    border: 1px solid rgba(255, 255, 255, 0.08);
  }
  QPushButton#ghostAction:hover {
    background: rgba(255, 255, 255, 0.06);
    color: #f1f5f9;
  }

  /* Nav Buttons */
  QPushButton#navButton {
    text-align: left;
    background: transparent;
    color: #94a3b8;
    border: 1px solid transparent;
    padding: 10px 14px;
    min-height: 20px;
    border-radius: 9px;
    font-weight: 500;
    font-size: 9.5pt;
  }
  QPushButton#navButton:hover {
    background: rgba(255, 255, 255, 0.05);
    color: #f1f5f9;
  }
  QPushButton#navButton:checked {
    background: rgba(59, 130, 246, 0.16);
    color: #60a5fa;
    border: 1px solid rgba(59, 130, 246, 0.3);
    border-left: 3px solid #3b82f6;
    font-weight: 700;
  }
  QLabel#navSection {
    color: #64748b;
    font-size: 7.5pt;
    font-weight: 800;
    letter-spacing: 1.2px;
    padding: 14px 12px 4px 12px;
  }

  /* Metric Cards */
  QFrame#metricCard {
    background: #111827;
    border: 1px solid rgba(255, 255, 255, 0.08);
    border-radius: 14px;
  }
  QFrame#metricCardLarge {
    background: qlineargradient(x1:0, y1:0, x2:1, y2:1,
      stop:0 #0f1c32, stop:1 #112845);
    border: 1px solid rgba(59, 130, 246, 0.35);
    border-radius: 14px;
  }
  QFrame#bentoPanel {
    background: #111827;
    border: 1px solid rgba(255, 255, 255, 0.08);
    border-radius: 14px;
  }
  QLabel#metricCaption {
    color: #94a3b8;
    font-size: 8pt;
    font-weight: 700;
    letter-spacing: 0.8px;
  }
  QLabel#metricValue {
    color: #ffffff;
    font-size: 24pt;
    font-weight: 800;
  }
  QLabel#metricDetail {
    color: #64748b;
    font-size: 8.5pt;
  }

  /* Form Controls */
  QLineEdit, QTextEdit, QPlainTextEdit, QComboBox, QSpinBox, QDoubleSpinBox, QDateEdit, QDateTimeEdit {
    background: #0d1424;
    color: #f1f5f9;
    border: 1px solid #1e293b;
    border-radius: 8px;
    padding: 7px 12px;
    selection-background-color: #2563eb;
    min-height: 18px;
    font-size: 9.5pt;
  }
  QLineEdit:focus, QTextEdit:focus, QPlainTextEdit:focus, QComboBox:focus,
  QSpinBox:focus, QDoubleSpinBox:focus, QDateEdit:focus, QDateTimeEdit:focus {
    border: 1px solid #3b82f6;
    background: #0f1a2e;
  }
  QLineEdit:disabled, QTextEdit:disabled, QPlainTextEdit:disabled, QComboBox:disabled,
  QSpinBox:disabled, QDoubleSpinBox:disabled, QDateEdit:disabled, QDateTimeEdit:disabled {
    color: #475569;
    background: #080d16;
    border-color: #162032;
  }
  QComboBox::drop-down {
    border: none; width: 24px;
  }
  QComboBox QAbstractItemView {
    background: #0f172a;
    color: #f1f5f9;
    selection-background-color: rgba(59, 130, 246, 0.3);
    border: 1px solid #334155;
    outline: 0;
    border-radius: 8px;
    padding: 4px;
  }
  QCheckBox, QRadioButton {
    background: transparent; color: #cbd5e1; spacing: 8px;
  }
  QGroupBox {
    border: 1px solid rgba(255, 255, 255, 0.08);
    border-radius: 12px;
    margin-top: 12px;
    padding: 14px 12px 12px 12px;
    color: #cbd5e1;
    font-weight: 600;
    background: rgba(255, 255, 255, 0.02);
  }
  QGroupBox::title {
    subcontrol-origin: margin; left: 14px; padding: 0 6px;
  }
  QProgressBar {
    background: #0a0f1d;
    color: #ffffff;
    border: 1px solid rgba(255, 255, 255, 0.08);
    border-radius: 6px;
    text-align: center;
    font-size: 8pt;
    font-weight: 700;
  }
  QProgressBar::chunk {
    background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #0ea5e9, stop:1 #3b82f6);
    border-radius: 5px;
  }

  /* Tables */
  QTableWidget {
    background: #111827;
    alternate-background-color: #0d1424;
    color: #e2e8f0;
    border: 1px solid rgba(255, 255, 255, 0.08);
    border-radius: 12px;
    gridline-color: rgba(255, 255, 255, 0.03);
    selection-background-color: rgba(59, 130, 246, 0.22);
    selection-color: #ffffff;
    outline: 0;
  }
  QTableWidget::item {
    padding: 6px 10px;
    border-bottom: 1px solid rgba(255, 255, 255, 0.03);
  }
  QHeaderView::section {
    background: #162032;
    color: #94a3b8;
    padding: 10px 10px;
    border: none;
    border-bottom: 1px solid rgba(255, 255, 255, 0.08);
    font-weight: 700;
    font-size: 8.5pt;
    letter-spacing: 0.3px;
  }

  /* Scrollbars */
  QScrollBar:vertical {
    background: transparent; width: 8px; margin: 4px 2px; border-radius: 4px;
  }
  QScrollBar::handle:vertical {
    background: #1e293b; min-height: 28px; border-radius: 4px;
  }
  QScrollBar::handle:vertical:hover { background: #334155; }
  QScrollBar:horizontal {
    background: transparent; height: 8px; margin: 2px 4px; border-radius: 4px;
  }
  QScrollBar::handle:horizontal {
    background: #1e293b; min-width: 28px; border-radius: 4px;
  }
  QScrollBar::add-line, QScrollBar::sub-line { height: 0; width: 0; }

  QToolTip {
    background: #0f172a;
    color: #f8fafc;
    border: 1px solid #334155;
    padding: 6px 10px;
    border-radius: 6px;
    font-size: 8.5pt;
  }
  QMenu {
    background: #0f172a;
    color: #f1f5f9;
    border: 1px solid #334155;
    padding: 6px;
    border-radius: 10px;
  }
  QMenu::item {
    padding: 7px 24px 7px 12px; border-radius: 6px;
  }
  QMenu::item:selected {
    background: rgba(59, 130, 246, 0.25); color: #ffffff;
  }
  QPushButton:focus { border: 2px solid #3b82f6; }
  QTableWidget:focus { border: 1px solid #3b82f6; }
  QDialog, QMessageBox {
    background: #0f172a;
    color: #f1f5f9;
  }
  QDialogButtonBox QPushButton, QMessageBox QPushButton { min-width: 86px; }
  QStatusBar {
    background: transparent;
    color: #64748b;
    font-size: 8.5pt;
  }
  QStatusBar::item { border: none; }
)THEME");
}

QString lightThemeQss() {
  return QString::fromUtf8(R"THEME(
  QMainWindow, QWidget {
    background-color: #f8fafc;
    color: #0f172a;
    font-family: "Segoe UI", -apple-system, BlinkMacSystemFont, "Inter", "Arial", sans-serif;
    font-size: 9.5pt;
  }
  QWidget#appRoot {
    background: qlineargradient(x1:0, y1:0, x2:1, y2:1,
      stop:0 #f1f5f9, stop:0.5 #f8fafc, stop:1 #e2e8f0);
  }
  QLabel {
    background: transparent;
    color: #475569;
  }
  QLabel#appTitle {
    color: #0f172a;
    font-size: 15pt;
    font-weight: 800;
    letter-spacing: 0.5px;
  }
  QLabel#appSubtitle {
    color: #64748b;
    font-size: 8.5pt;
  }
  QLabel#dashboardHeading {
    color: #0f172a;
    font-size: 20pt;
    font-weight: 800;
  }
  QFrame#topPanel {
    background: #ffffff;
    border: 1px solid #e2e8f0;
    border-radius: 14px;
  }
  QFrame#sidebar {
    background: #ffffff;
    border: 1px solid #e2e8f0;
    border-radius: 14px;
  }
  QLabel#connectionStatus {
    color: #15803d;
    background: #dcfce7;
    border: 1px solid #86efac;
    border-radius: 16px;
    padding: 6px 14px;
    font-size: 8.5pt;
    font-weight: 600;
  }
  QLabel#connectionStatusError {
    color: #b91c1c;
    background: #fee2e2;
    border: 1px solid #fca5a5;
    border-radius: 16px;
    padding: 6px 14px;
    font-size: 8.5pt;
    font-weight: 600;
  }
  QTabWidget::pane {
    background: transparent;
    border: none;
  }
  QTabBar::tab {
    height: 0; width: 0; padding: 0; margin: 0; border: none;
  }

  /* PushButtons */
  QPushButton {
    background: #ffffff;
    color: #1e293b;
    border: 1px solid #cbd5e1;
    border-radius: 8px;
    padding: 8px 14px;
    min-height: 18px;
    font-weight: 600;
    font-size: 9pt;
  }
  QPushButton:hover {
    background: #f1f5f9;
    border-color: #94a3b8;
    color: #0f172a;
  }
  QPushButton:pressed {
    background: #e2e8f0;
  }
  QPushButton:disabled {
    color: #94a3b8;
    background: #f8fafc;
    border-color: #e2e8f0;
  }
  QPushButton#primaryAction {
    background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
      stop:0 #2563eb, stop:1 #3b82f6);
    color: #ffffff;
    border: 1px solid #2563eb;
    font-weight: 700;
  }
  QPushButton#primaryAction:hover {
    background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
      stop:0 #1d4ed8, stop:1 #2563eb);
    border-color: #1d4ed8;
  }
  QPushButton#secondaryAction {
    background: #ffffff;
    color: #1e293b;
    border: 1px solid #cbd5e1;
  }
  QPushButton#secondaryAction:hover {
    background: #f1f5f9;
    border-color: #94a3b8;
    color: #0f172a;
  }
  QPushButton#dangerAction {
    background: #fef2f2;
    color: #b91c1c;
    border: 1px solid #fecaca;
  }
  QPushButton#dangerAction:hover {
    background: #fee2e2;
    border-color: #ef4444;
  }
  QPushButton#ghostAction {
    background: transparent;
    color: #64748b;
    border: 1px solid #e2e8f0;
  }
  QPushButton#ghostAction:hover {
    background: #f1f5f9;
    color: #0f172a;
  }

  /* Nav Buttons */
  QPushButton#navButton {
    text-align: left;
    background: transparent;
    color: #475569;
    border: 1px solid transparent;
    padding: 10px 14px;
    min-height: 20px;
    border-radius: 9px;
    font-weight: 500;
    font-size: 9.5pt;
  }
  QPushButton#navButton:hover {
    background: #f1f5f9;
    color: #0f172a;
  }
  QPushButton#navButton:checked {
    background: #eff6ff;
    color: #1d4ed8;
    border: 1px solid #bfdbfe;
    border-left: 3px solid #2563eb;
    font-weight: 700;
  }
  QLabel#navSection {
    color: #94a3b8;
    font-size: 7.5pt;
    font-weight: 800;
    letter-spacing: 1.2px;
    padding: 14px 12px 4px 12px;
  }

  /* Metric Cards */
  QFrame#metricCard {
    background: #ffffff;
    border: 1px solid #e2e8f0;
    border-radius: 14px;
  }
  QFrame#metricCardLarge {
    background: qlineargradient(x1:0, y1:0, x2:1, y2:1,
      stop:0 #eff6ff, stop:1 #e0f2fe);
    border: 1px solid #bfdbfe;
    border-radius: 14px;
  }
  QFrame#bentoPanel {
    background: #ffffff;
    border: 1px solid #e2e8f0;
    border-radius: 14px;
  }
  QLabel#metricCaption {
    color: #64748b;
    font-size: 8pt;
    font-weight: 700;
    letter-spacing: 0.8px;
  }
  QLabel#metricValue {
    color: #0f172a;
    font-size: 24pt;
    font-weight: 800;
  }
  QLabel#metricDetail {
    color: #94a3b8;
    font-size: 8.5pt;
  }

  /* Form Controls */
  QLineEdit, QTextEdit, QPlainTextEdit, QComboBox, QSpinBox, QDoubleSpinBox, QDateEdit, QDateTimeEdit {
    background: #ffffff;
    color: #0f172a;
    border: 1px solid #cbd5e1;
    border-radius: 8px;
    padding: 7px 12px;
    selection-background-color: #2563eb;
    selection-color: #ffffff;
    min-height: 18px;
    font-size: 9.5pt;
  }
  QLineEdit:focus, QTextEdit:focus, QPlainTextEdit:focus, QComboBox:focus,
  QSpinBox:focus, QDoubleSpinBox:focus, QDateEdit:focus, QDateTimeEdit:focus {
    border: 1px solid #2563eb;
    background: #ffffff;
  }
  QLineEdit:disabled, QTextEdit:disabled, QPlainTextEdit:disabled, QComboBox:disabled,
  QSpinBox:disabled, QDoubleSpinBox:disabled, QDateEdit:disabled, QDateTimeEdit:disabled {
    color: #94a3b8;
    background: #f8fafc;
    border-color: #e2e8f0;
  }
  QComboBox::drop-down {
    border: none; width: 24px;
  }
  QComboBox QAbstractItemView {
    background: #ffffff;
    color: #0f172a;
    selection-background-color: #eff6ff;
    selection-color: #1d4ed8;
    border: 1px solid #cbd5e1;
    outline: 0;
    border-radius: 8px;
    padding: 4px;
  }
  QCheckBox, QRadioButton {
    background: transparent; color: #334155; spacing: 8px;
  }
  QGroupBox {
    border: 1px solid #e2e8f0;
    border-radius: 12px;
    margin-top: 12px;
    padding: 14px 12px 12px 12px;
    color: #334155;
    font-weight: 600;
    background: #ffffff;
  }
  QGroupBox::title {
    subcontrol-origin: margin; left: 14px; padding: 0 6px;
  }
  QProgressBar {
    background: #f1f5f9;
    color: #0f172a;
    border: 1px solid #e2e8f0;
    border-radius: 6px;
    text-align: center;
    font-size: 8pt;
    font-weight: 700;
  }
  QProgressBar::chunk {
    background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #0ea5e9, stop:1 #2563eb);
    border-radius: 5px;
  }

  /* Tables */
  QTableWidget {
    background: #ffffff;
    alternate-background-color: #f8fafc;
    color: #0f172a;
    border: 1px solid #e2e8f0;
    border-radius: 12px;
    gridline-color: #f1f5f9;
    selection-background-color: #eff6ff;
    selection-color: #1d4ed8;
    outline: 0;
  }
  QTableWidget::item {
    padding: 6px 10px;
    border-bottom: 1px solid #f1f5f9;
  }
  QHeaderView::section {
    background: #f1f5f9;
    color: #475569;
    padding: 10px 10px;
    border: none;
    border-bottom: 1px solid #e2e8f0;
    font-weight: 700;
    font-size: 8.5pt;
    letter-spacing: 0.3px;
  }

  /* Scrollbars */
  QScrollBar:vertical {
    background: transparent; width: 8px; margin: 4px 2px; border-radius: 4px;
  }
  QScrollBar::handle:vertical {
    background: #cbd5e1; min-height: 28px; border-radius: 4px;
  }
  QScrollBar::handle:vertical:hover { background: #94a3b8; }
  QScrollBar:horizontal {
    background: transparent; height: 8px; margin: 2px 4px; border-radius: 4px;
  }
  QScrollBar::handle:horizontal {
    background: #cbd5e1; min-width: 28px; border-radius: 4px;
  }
  QScrollBar::add-line, QScrollBar::sub-line { height: 0; width: 0; }

  QToolTip {
    background: #0f172a;
    color: #f8fafc;
    border: 1px solid #334155;
    padding: 6px 10px;
    border-radius: 6px;
    font-size: 8.5pt;
  }
  QMenu {
    background: #ffffff;
    color: #0f172a;
    border: 1px solid #cbd5e1;
    padding: 6px;
    border-radius: 10px;
  }
  QMenu::item {
    padding: 7px 24px 7px 12px; border-radius: 6px;
  }
  QMenu::item:selected {
    background: #eff6ff; color: #1d4ed8;
  }
  QPushButton:focus { border: 2px solid #2563eb; }
  QTableWidget:focus { border: 1px solid #2563eb; }
  QDialog, QMessageBox {
    background: #ffffff;
    color: #0f172a;
  }
  QDialogButtonBox QPushButton, QMessageBox QPushButton { min-width: 86px; }
  QStatusBar {
    background: transparent;
    color: #64748b;
    font-size: 8.5pt;
  }
  QStatusBar::item { border: none; }
)THEME");
}

void styleStatusCell(QTableWidget *table, int row, int column) {
  if (!table) return;
  auto *item = table->item(row, column);
  if (!item) return;
  const QString status = item->text().trimmed().toUpper();
  QColor background, foreground;
  if (g_isDarkMode) {
    if (status.contains("ACTIVE") || status == "PAID" || status == "APPROVED" || status == "RESOLVED" || status == "COMPLETED" || status == "CHECKED_OUT" || status == "AVAILABLE" || status == "GRADUATED") {
      background = QColor(16, 75, 45); foreground = QColor(74, 222, 128);
    } else if (status.contains("PENDING") || status == "OPEN" || status == "IN_PROGRESS" || status == "PARTIAL" || status == "OCCUPIED" || status == "IN_USE" || status == "SUBMITTED" || status == "INSIDE") {
      background = QColor(85, 55, 12); foreground = QColor(251, 191, 36);
    } else if (status.contains("INACTIVE") || status == "UNPAID" || status == "OVERDUE" || status == "REJECTED" || status == "CLOSED" || status == "CANCELLED" || status == "VACATED" || status == "MAINTENANCE" || status == "CHECKED_IN" || status == "FAILED") {
      background = QColor(85, 20, 25); foreground = QColor(248, 113, 113);
    } else {
      background = QColor(30, 41, 59); foreground = QColor(148, 163, 184);
    }
  } else {
    if (status.contains("ACTIVE") || status == "PAID" || status == "APPROVED" || status == "RESOLVED" || status == "COMPLETED" || status == "CHECKED_OUT" || status == "AVAILABLE" || status == "GRADUATED") {
      background = QColor(220, 252, 231); foreground = QColor(21, 128, 61);
    } else if (status.contains("PENDING") || status == "OPEN" || status == "IN_PROGRESS" || status == "PARTIAL" || status == "OCCUPIED" || status == "IN_USE" || status == "SUBMITTED" || status == "INSIDE") {
      background = QColor(254, 243, 199); foreground = QColor(180, 83, 9);
    } else if (status.contains("INACTIVE") || status == "UNPAID" || status == "OVERDUE" || status == "REJECTED" || status == "CLOSED" || status == "CANCELLED" || status == "VACATED" || status == "MAINTENANCE" || status == "CHECKED_IN" || status == "FAILED") {
      background = QColor(254, 226, 226); foreground = QColor(185, 28, 28);
    } else {
      background = QColor(241, 245, 249); foreground = QColor(71, 85, 105);
    }
  }
  item->setBackground(background);
  item->setForeground(foreground);
  QFont font = item->font(); font.setBold(true); item->setFont(font);
  item->setTextAlignment(Qt::AlignCenter);
  item->setToolTip("Status: " + item->text());
}
void styleStatusColumn(QTableWidget *table, int column) {
  if (!table || column < 0 || column >= table->columnCount()) return;
  for (int row = 0; row < table->rowCount(); ++row) styleStatusCell(table, row, column);
}
void setupTable(QTableWidget *t, const QStringList &headers) {
  t->setColumnCount(headers.size()); t->setHorizontalHeaderLabels(headers); styleTable(t);
  t->verticalHeader()->setDefaultSectionSize(36);
  t->horizontalHeader()->setMinimumSectionSize(76);
  t->horizontalHeader()->setHighlightSections(false);
  t->setWordWrap(false);
  t->setShowGrid(false);
  for (int column = 0; column < headers.size(); ++column) {
    if (auto *header = t->horizontalHeaderItem(column))
      header->setToolTip(headers.at(column));
  }
  t->setContextMenuPolicy(Qt::CustomContextMenu);
  QObject::connect(t, &QTableWidget::customContextMenuRequested, t, [t](const QPoint &pos) {
    const int row = t->rowAt(pos.y());
    if (row < 0) return;
    t->selectRow(row);
    QMenu menu(t);
    QAction *copyAction = menu.addAction("Copy selected row");
    QAction *chosen = menu.exec(t->viewport()->mapToGlobal(pos));
    if (chosen != copyAction) return;
    QStringList cells;
    for (int col = 0; col < t->columnCount(); ++col) {
      if (t->isColumnHidden(col)) continue;
      QTableWidgetItem *item = t->item(row, col);
      QString value = item ? item->text() : QString();
      value.replace('\t', ' '); value.replace('\r', ' '); value.replace('\n', ' ');
      cells << value;
    }
    QApplication::clipboard()->setText(cells.join('\t'));
  });
  auto *copyShortcut = new QShortcut(QKeySequence::Copy, t);
  copyShortcut->setContext(Qt::WidgetWithChildrenShortcut);
  QObject::connect(copyShortcut, &QShortcut::activated, t, [t]() {
    const QModelIndexList indexes = t->selectionModel()->selectedIndexes();
    if (indexes.isEmpty()) return;
    int minRow = indexes.first().row(), maxRow = minRow;
    int minCol = indexes.first().column(), maxCol = minCol;
    for (const QModelIndex &index : indexes) {
      minRow = qMin(minRow, index.row()); maxRow = qMax(maxRow, index.row());
      minCol = qMin(minCol, index.column()); maxCol = qMax(maxCol, index.column());
    }
    QStringList lines;
    for (int row = minRow; row <= maxRow; ++row) {
      QStringList cells;
      for (int col = minCol; col <= maxCol; ++col) {
        if (t->isColumnHidden(col)) continue;
        QTableWidgetItem *item = t->item(row, col);
        QString value = item ? item->text() : QString();
        value.replace('\t', ' '); value.replace('\r', ' '); value.replace('\n', ' ');
        cells << value;
      }
      lines << cells.join('\t');
    }
    QApplication::clipboard()->setText(lines.join('\n'));
  });
}
QString csvCell(QString value) {
    value.replace("\"", "\"\"");
    if (!value.isEmpty()) {
        const QChar first = value.at(0);
        if (first == QChar('=') || first == QChar('+') || first == QChar('-') ||
            first == QChar('@') || first == QChar('\t') || first == QChar('\r')) {
            value.prepend('\'');
        }
    }
    return QString("\"") + value + QString("\"");
}
} // namespace

class OccupancyDonutWidget : public QWidget {
public:
    explicit OccupancyDonutWidget(QWidget *parent = nullptr) : QWidget(parent) {
        setMinimumSize(220, 200);
    }
    void setData(int total, int occupied, int maintenance = 0) {
        total_ = total;
        occupied_ = occupied;
        maintenance_ = maintenance;
        update();
    }
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);

        const int w = width();
        const int h = height();
        const int size = qMin(w, h - 36);
        const QRectF rect((w - size) / 2.0, 8, size, size);

        const double innerRadius = (size / 2.0) * 0.62;
        const QPointF center = rect.center();

        const int avail = qMax(0, total_ - occupied_ - maintenance_);
        const double pct = total_ > 0 ? (100.0 * occupied_ / total_) : 0.0;

        // Base track circle
        p.setPen(Qt::NoPen);
        p.setBrush(g_isDarkMode ? QColor(30, 41, 59) : QColor(226, 232, 240));
        p.drawEllipse(rect);

        if (total_ > 0) {
            int startAngle = 90 * 16;
            int occSpan = -static_cast<int>((360.0 * occupied_ / total_) * 16);
            if (occSpan != 0) {
                p.setBrush(QColor(59, 130, 246));
                p.drawPie(rect, startAngle, occSpan);
                startAngle += occSpan;
            }
            int maintSpan = -static_cast<int>((360.0 * maintenance_ / total_) * 16);
            if (maintSpan != 0) {
                p.setBrush(QColor(245, 158, 11));
                p.drawPie(rect, startAngle, maintSpan);
                startAngle += maintSpan;
            }
            int availSpan = -static_cast<int>((360.0 * avail / total_) * 16);
            if (availSpan != 0) {
                p.setBrush(QColor(16, 185, 129));
                p.drawPie(rect, startAngle, availSpan);
            }
        }

        // Inner circle hole
        p.setBrush(g_isDarkMode ? QColor(17, 24, 39) : QColor(255, 255, 255));
        p.drawEllipse(center, innerRadius, innerRadius);

        // Center percentage & text
        QFont font = p.font();
        font.setBold(true);
        font.setPointSize(15);
        p.setFont(font);
        p.setPen(g_isDarkMode ? QColor(241, 245, 249) : QColor(15, 23, 42));
        p.drawText(QRectF(center.x() - innerRadius, center.y() - 18, innerRadius * 2, 22), Qt::AlignCenter, QString("%1%").arg(pct, 0, 'f', 1));

        font.setPointSize(8);
        font.setBold(false);
        p.setFont(font);
        p.setPen(g_isDarkMode ? QColor(148, 163, 184) : QColor(100, 116, 139));
        p.drawText(QRectF(center.x() - innerRadius, center.y() + 5, innerRadius * 2, 16), Qt::AlignCenter, "Occupied");

        // Legend
        int legendY = h - 22;
        font.setPointSize(8);
        font.setBold(true);
        p.setFont(font);

        auto drawDot = [&](int x, const QColor &c, const QString &text) -> int {
            p.setPen(Qt::NoPen);
            p.setBrush(c);
            p.drawEllipse(x, legendY + 2, 8, 8);
            p.setPen(g_isDarkMode ? QColor(203, 213, 225) : QColor(71, 85, 105));
            p.drawText(x + 12, legendY + 10, text);
            QFontMetrics fm(font);
            return x + 16 + fm.horizontalAdvance(text) + 12;
        };

        int curX = qMax(10, (w - 220) / 2);
        curX = drawDot(curX, QColor(59, 130, 246), QString("Occupied (%1)").arg(occupied_));
        curX = drawDot(curX, QColor(16, 185, 129), QString("Available (%1)").arg(avail));
    }
private:
    int total_ = 0;
    int occupied_ = 0;
    int maintenance_ = 0;
};

class RevenueBarWidget : public QWidget {
public:
    explicit RevenueBarWidget(QWidget *parent = nullptr) : QWidget(parent) {
        setMinimumSize(280, 200);
    }
    void setData(double paid, double pending) {
        paid_ = paid;
        pending_ = pending;
        update();
    }
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);

        const int w = width();
        const int h = height();
        const double maxVal = qMax(1.0, qMax(paid_, pending_) * 1.25);

        const int left = 24;
        const int right = 24;
        const int top = 22;
        const int bottom = 45;
        const int chartHeight = h - top - bottom;
        const int chartWidth = w - left - right;

        // Baseline
        p.setPen(QPen(g_isDarkMode ? QColor(51, 65, 85) : QColor(203, 213, 225), 1));
        p.drawLine(left, h - bottom, w - right, h - bottom);

        const int barW = qMin(65, chartWidth / 4);

        // Bar 1: Paid Fees
        const int bar1X = left + (chartWidth / 4) - (barW / 2);
        const int bar1H = qMax(4, static_cast<int>((paid_ / maxVal) * chartHeight));
        const int bar1Y = (h - bottom) - bar1H;

        QLinearGradient g1(bar1X, bar1Y, bar1X, h - bottom);
        g1.setColorAt(0, QColor(16, 185, 129));
        g1.setColorAt(1, QColor(5, 150, 105));
        p.setPen(Qt::NoPen);
        p.setBrush(g1);
        p.drawRoundedRect(QRectF(bar1X, bar1Y, barW, bar1H), 6, 6);

        // Bar 2: Pending Dues
        const int bar2X = left + (3 * chartWidth / 4) - (barW / 2);
        const int bar2H = qMax(4, static_cast<int>((pending_ / maxVal) * chartHeight));
        const int bar2Y = (h - bottom) - bar2H;

        QLinearGradient g2(bar2X, bar2Y, bar2X, h - bottom);
        g2.setColorAt(0, QColor(245, 158, 11));
        g2.setColorAt(1, QColor(217, 119, 6));
        p.setPen(Qt::NoPen);
        p.setBrush(g2);
        p.drawRoundedRect(QRectF(bar2X, bar2Y, barW, bar2H), 6, 6);

        // Value text above bars
        QFont font = p.font();
        font.setPointSize(8);
        font.setBold(true);
        p.setFont(font);

        p.setPen(g_isDarkMode ? QColor(241, 245, 249) : QColor(15, 23, 42));
        auto formatCur = [](double val) {
            return QString("₹%1").arg(QString::number(val, 'f', 0));
        };
        p.drawText(QRectF(bar1X - 35, bar1Y - 20, barW + 70, 18), Qt::AlignCenter, formatCur(paid_));
        p.drawText(QRectF(bar2X - 35, bar2Y - 20, barW + 70, 18), Qt::AlignCenter, formatCur(pending_));

        // Subtext under bars
        font.setPointSize(8);
        font.setBold(false);
        p.setFont(font);
        p.setPen(g_isDarkMode ? QColor(148, 163, 184) : QColor(100, 116, 139));
        p.drawText(QRectF(bar1X - 35, h - bottom + 8, barW + 70, 18), Qt::AlignCenter, "Paid / Collected");
        p.drawText(QRectF(bar2X - 35, h - bottom + 8, barW + 70, 18), Qt::AlignCenter, "Pending Dues");
    }
private:
    double paid_ = 0.0;
    double pending_ = 0.0;
};

class ComplaintDonutWidget : public QWidget {
public:
    explicit ComplaintDonutWidget(QWidget *parent = nullptr) : QWidget(parent) {
        setMinimumSize(220, 200);
    }
    void setData(int pending, int inProgress, int resolved, int total) {
        pending_ = pending;
        inProgress_ = inProgress;
        resolved_ = resolved;
        total_ = total;
        update();
    }
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);

        const int w = width();
        const int h = height();
        const int size = qMin(w, h - 36);
        const QRectF rect((w - size) / 2.0, 8, size, size);

        const double innerRadius = (size / 2.0) * 0.62;
        const QPointF center = rect.center();

        const double pctResolved = total_ > 0 ? (100.0 * resolved_ / total_) : 100.0;

        p.setPen(Qt::NoPen);
        p.setBrush(g_isDarkMode ? QColor(30, 41, 59) : QColor(226, 232, 240));
        p.drawEllipse(rect);

        if (total_ > 0) {
            int startAngle = 90 * 16;
            int resSpan = -static_cast<int>((360.0 * resolved_ / total_) * 16);
            if (resSpan != 0) {
                p.setBrush(QColor(16, 185, 129));
                p.drawPie(rect, startAngle, resSpan);
                startAngle += resSpan;
            }
            int inProgSpan = -static_cast<int>((360.0 * inProgress_ / total_) * 16);
            if (inProgSpan != 0) {
                p.setBrush(QColor(59, 130, 246));
                p.drawPie(rect, startAngle, inProgSpan);
                startAngle += inProgSpan;
            }
            int pendSpan = -static_cast<int>((360.0 * pending_ / total_) * 16);
            if (pendSpan != 0) {
                p.setBrush(QColor(245, 158, 11));
                p.drawPie(rect, startAngle, pendSpan);
            }
        }

        p.setBrush(g_isDarkMode ? QColor(17, 24, 39) : QColor(255, 255, 255));
        p.drawEllipse(center, innerRadius, innerRadius);

        QFont font = p.font();
        font.setBold(true);
        font.setPointSize(15);
        p.setFont(font);
        p.setPen(g_isDarkMode ? QColor(241, 245, 249) : QColor(15, 23, 42));
        p.drawText(QRectF(center.x() - innerRadius, center.y() - 18, innerRadius * 2, 22), Qt::AlignCenter, QString("%1%").arg(pctResolved, 0, 'f', 0));

        font.setPointSize(8);
        font.setBold(false);
        p.setFont(font);
        p.setPen(g_isDarkMode ? QColor(148, 163, 184) : QColor(100, 116, 139));
        p.drawText(QRectF(center.x() - innerRadius, center.y() + 5, innerRadius * 2, 16), Qt::AlignCenter, "Resolved");

        int legendY = h - 22;
        font.setPointSize(8);
        font.setBold(true);
        p.setFont(font);

        auto drawDot = [&](int x, const QColor &c, const QString &text) -> int {
            p.setPen(Qt::NoPen);
            p.setBrush(c);
            p.drawEllipse(x, legendY + 2, 8, 8);
            p.setPen(g_isDarkMode ? QColor(203, 213, 225) : QColor(71, 85, 105));
            p.drawText(x + 12, legendY + 10, text);
            QFontMetrics fm(font);
            return x + 16 + fm.horizontalAdvance(text) + 8;
        };

        int curX = qMax(4, (w - 240) / 2);
        curX = drawDot(curX, QColor(16, 185, 129), QString("Res (%1)").arg(resolved_));
        curX = drawDot(curX, QColor(59, 130, 246), QString("Prog (%1)").arg(inProgress_));
        curX = drawDot(curX, QColor(245, 158, 11), QString("Open (%1)").arg(pending_));
    }
private:
    int pending_ = 0;
    int inProgress_ = 0;
    int resolved_ = 0;
    int total_ = 0;
};

static bool saveDocument(QWidget *parent, const QString &title, const QString &defaultBaseName, const QString &htmlContent) {
    const QString path = QFileDialog::getSaveFileName(
        parent, title, defaultBaseName + ".pdf",
        "PDF files (*.pdf);;HTML files (*.html);;All files (*)");
    if (path.isEmpty()) return false;

    if (path.endsWith(".pdf", Qt::CaseInsensitive)) {
        QSaveFile file(path);
        if (!file.open(QIODevice::WriteOnly)) {
            QMessageBox::critical(parent, title, file.errorString());
            return false;
        }
        {
            QPdfWriter writer(&file);
            writer.setPageSize(QPageSize(QPageSize::A4));
            writer.setPageMargins(QMarginsF(12, 12, 12, 12), QPageLayout::Millimeter);
            writer.setResolution(300);
            QTextDocument doc;
            doc.setHtml(htmlContent);
            doc.print(&writer);
        }
        if (file.size() == 0 || !file.commit()) {
            QMessageBox::critical(parent, title, "Could not finish writing the PDF. " + file.errorString());
            return false;
        }
        QMessageBox::information(parent, title, "PDF generated successfully!\n" + path);
        QDesktopServices::openUrl(QUrl::fromLocalFile(path));
        return true;
    } else {
        QFile file(path);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            QMessageBox::critical(parent, title, "Could not save file:\n" + file.errorString());
            return false;
        }
        QTextStream out(&file);
        out.setEncoding(QStringConverter::Utf8);
        out << htmlContent;
        file.close();
        QMessageBox::information(parent, title, "Document saved successfully:\n" + path);
        QDesktopServices::openUrl(QUrl::fromLocalFile(path));
        return true;
    }
}

StarterWindow::StarterWindow(const UserSession &session, QWidget *parent) : QMainWindow(parent), session_(session) {
  if (!session_.isValid() || session_.isStudent()) {
    QTimer::singleShot(0, this, [this] { close(); });
    return;
  }
  setWindowTitle("HOSTEL ACCOMADATION MANAGEMENT SYSTEM");
  // Start at a common laptop resolution and permit smaller usable windows.
  // Layouts and table scrollbars handle content that cannot fit horizontally.
  resize(1366, 768);
  setMinimumSize(900, 600);

  auto *central = new QWidget(this);
  central->setObjectName("appRoot");
  auto *root = new QVBoxLayout(central);
  root->setContentsMargins(16, 12, 16, 12);
  root->setSpacing(12);

  // Top header panel
  auto *topPanel = new QFrame(central);
  topPanel->setObjectName("topPanel");
  auto *topLayout = new QVBoxLayout(topPanel);
  topLayout->setContentsMargins(18, 10, 18, 10);
  topLayout->setSpacing(8);

  // Left: Brand logo & title
  auto *headerIdentityRow = new QHBoxLayout;
  headerIdentityRow->setSpacing(14);
  auto *brandRow = new QHBoxLayout;
  brandRow->setSpacing(10);
  auto *logoIcon = new QLabel("<span style='background:#2563eb; color:#ffffff; padding:6px 10px; border-radius:8px; font-size:12pt; font-weight:800;'>🏢</span>", topPanel);
  logoIcon->setTextFormat(Qt::RichText);
  auto *brandColumn = new QVBoxLayout;
  brandColumn->setSpacing(1);
  auto *title = new QLabel("HOSTEL ACCOMADATION MANAGEMENT SYSTEM", topPanel);
  title->setWordWrap(true);
  title->setObjectName("appTitle");
  title->setTextFormat(Qt::RichText);
  brandColumn->addWidget(title);
  brandRow->addWidget(logoIcon);
  brandRow->addLayout(brandColumn);
  headerIdentityRow->addLayout(brandRow);
  headerIdentityRow->addStretch(1);

  // Center: Status Badge Pill
  statusLabel_ = new QLabel("● Database connected", topPanel);
  statusLabel_->setObjectName("connectionStatus");
  // Keep transient status text from wrapping into a tall, narrow badge that
  // stretches the entire header before the first refresh. Detailed errors go
  // in the tooltip/status bar, not into this compact connection indicator.
  statusLabel_->setWordWrap(false);
  statusLabel_->setMinimumWidth(112);
  statusLabel_->setMaximumWidth(170);
  statusLabel_->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
  headerIdentityRow->addWidget(statusLabel_);
  topLayout->addLayout(headerIdentityRow);

  // Right: Quick Actions & User Controls
  testButton_ = new QPushButton("⚡  Test DB", topPanel);
  testButton_->setObjectName("ghostAction");
  testButton_->setToolTip("Test the database connection");
  testButton_->setCursor(Qt::PointingHandCursor);

  auto *exportCurrentButton = new QPushButton("📥  Export CSV", topPanel);
  exportCurrentButton->setObjectName("secondaryAction");
  exportCurrentButton->setToolTip("Export the current view to CSV (Ctrl+E)");
  exportCurrentButton->setCursor(Qt::PointingHandCursor);

  auto *themeButton = new QPushButton(topPanel);
  themeButton->setObjectName("secondaryAction");
  themeButton->setToolTip("Toggle dark / light appearance");
  themeButton->setCursor(Qt::PointingHandCursor);

  auto *logoutButton = new QPushButton("Log out", topPanel);
  logoutButton->setObjectName("secondaryAction");
  logoutButton->setToolTip("End this session and close the application");
  logoutButton->setCursor(Qt::PointingHandCursor);

  auto *manageUsersButton = new QPushButton("👥  Manage users", topPanel);
  manageUsersButton->setObjectName("secondaryAction");
  manageUsersButton->setToolTip("Manage application user accounts");
  manageUsersButton->setVisible(session_.isAdmin());
  manageUsersButton->setCursor(Qt::PointingHandCursor);

  auto *changePasswordButton = new QPushButton(session_.isAdmin() ? QStringLiteral("ADMIN") : session_.role, topPanel);
  changePasswordButton->setObjectName("secondaryAction");
  changePasswordButton->setToolTip("Click to view account / change password");
  changePasswordButton->setCursor(Qt::PointingHandCursor);

  auto *backupButton = new QPushButton("💾  Backup DB", topPanel);
  backupButton->setObjectName("secondaryAction");
  backupButton->setToolTip("Create a complete SQL database backup");
  backupButton->setVisible(session_.isAdmin());
  backupButton->setCursor(Qt::PointingHandCursor);
  connect(backupButton, &QPushButton::clicked, this, [this] { backupDatabase(); });

  auto *restoreButton = new QPushButton("🔄  Restore DB", topPanel);
  restoreButton->setObjectName("secondaryAction");
  restoreButton->setToolTip("Restore database from an SQL backup file");
  restoreButton->setVisible(session_.isAdmin());
  restoreButton->setCursor(Qt::PointingHandCursor);
  connect(restoreButton, &QPushButton::clicked, this, [this] { restoreDatabase(); });

  alertsButton_ = new QPushButton("🔔  Alerts", topPanel);
  alertsButton_->setObjectName("secondaryAction");
  alertsButton_->setToolTip("View pending alerts, overdue leaves, and urgent complaints");
  alertsButton_->setCursor(Qt::PointingHandCursor);
  connect(alertsButton_, &QPushButton::clicked, this, [this] { showAlertsCenter(); });

  // Two aligned action rows keep every control visible without a scrollbar.
  auto *headerActionsRow1 = new QHBoxLayout;
  headerActionsRow1->setSpacing(6);
  headerActionsRow1->addStretch(1);
  headerActionsRow1->addWidget(testButton_);
  headerActionsRow1->addWidget(alertsButton_);
  headerActionsRow1->addWidget(exportCurrentButton);
  headerActionsRow1->addWidget(backupButton);
  headerActionsRow1->addWidget(restoreButton);
  topLayout->addLayout(headerActionsRow1);

  auto *headerActionsRow2 = new QHBoxLayout;
  headerActionsRow2->setSpacing(6);
  headerActionsRow2->addStretch(1);
  headerActionsRow2->addWidget(themeButton);
  headerActionsRow2->addWidget(manageUsersButton);
  headerActionsRow2->addWidget(changePasswordButton);
  headerActionsRow2->addWidget(logoutButton);
  topLayout->addLayout(headerActionsRow2);

  auto applyTheme = [this, themeButton](bool dark) {
    g_isDarkMode = dark;
    themeButton->setText(dark ? "☀️  Light mode" : "🌙  Dark mode");
    setStyleSheet(dark ? darkThemeQss() : lightThemeQss());
    if (studentsTable_) styleStatusColumn(studentsTable_, 6);
    if (roomsTable_) styleStatusColumn(roomsTable_, 8);
    if (allocationsTable_) styleStatusColumn(allocationsTable_, 9);
    if (complaintsTable_) styleStatusColumn(complaintsTable_, 7);
    if (visitorsTable_) styleStatusColumn(visitorsTable_, 10);
    if (leaveTable_) styleStatusColumn(leaveTable_, 8);
    if (paymentsTable_) styleStatusColumn(paymentsTable_, 8);
    if (occupancyDonut_) occupancyDonut_->update();
    if (revenueBar_) revenueBar_->update();
    if (complaintDonut_) complaintDonut_->update();
  };

  const bool savedDark = QSettings("HostelOS", "HostelAccommodationManagementSystem").value("darkMode", true).toBool();
  applyTheme(savedDark);

  connect(themeButton, &QPushButton::clicked, this, [applyTheme, themeButton]() {
    const bool dark = themeButton->text().contains("Light");
    QSettings settings("HostelOS", "HostelAccommodationManagementSystem");
    settings.setValue("darkMode", !dark);
    applyTheme(!dark);
  });
  connect(changePasswordButton, &QPushButton::clicked, this, [this] { changeOwnPassword(); });
  connect(logoutButton, &QPushButton::clicked, this, [this] { handleLogout(); });
  connect(manageUsersButton, &QPushButton::clicked, this, [this] { manageUsers(); });
  connect(exportCurrentButton, &QPushButton::clicked, this, [this] { exportCurrentTableCsv(); });
  connect(testButton_, &QPushButton::clicked, this, [this] { testConnection(); });

  auto *workspace = new QHBoxLayout;
  workspace->setSpacing(14);

  // Sidebar
  auto *sidebar = new QFrame(central);
  sidebar->setObjectName("sidebar");
  sidebar->setMinimumWidth(230);
  sidebar->setMaximumWidth(265);
  auto *sidebarLayout = new QVBoxLayout(sidebar);
  sidebarLayout->setContentsMargins(0, 0, 0, 0);
  auto *sidebarScroll = new QScrollArea(sidebar);
  sidebarScroll->setObjectName("sidebarScrollArea");
  sidebarScroll->setWidgetResizable(true);
  sidebarScroll->setFrameShape(QFrame::NoFrame);
  sidebarScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  sidebarScroll->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
  auto *sidebarContent = new QWidget;
  auto *sideLayout = new QVBoxLayout(sidebarContent);
  sideLayout->setContentsMargins(10, 12, 10, 12);
  sideLayout->setSpacing(4);
  sidebarScroll->setWidget(sidebarContent);
  sidebarLayout->addWidget(sidebarScroll);

  auto addSection = [sideLayout](const QString &name) {
    auto *label = new QLabel(name);
    label->setObjectName("navSection");
    sideLayout->addWidget(label);
  };

  auto *tabs = new QTabWidget(central);
  tabs->tabBar()->hide();
  mainTabs_ = tabs;

  // Keyboard shortcuts
  auto *helpShortcut = new QShortcut(QKeySequence::HelpContents, this);
  helpShortcut->setContext(Qt::WindowShortcut);
  connect(helpShortcut, &QShortcut::activated, this, [this]() {
    QMessageBox::information(this, "Keyboard Shortcuts Reference",
      "Keyboard Shortcuts\n\n"
      "Ctrl+F    — Focus search input in active section\n"
      "Ctrl+1..9 — Switch to corresponding tab\n"
      "Ctrl+R    — Refresh active section data\n"
      "Ctrl+E    — Export current table to CSV\n"
      "Ctrl+C    — Copy selected table cells\n"
      "F1        — Show this shortcut reference\n");
  });

  auto *findShortcut = new QShortcut(QKeySequence::Find, this);
  findShortcut->setContext(Qt::WindowShortcut);
  connect(findShortcut, &QShortcut::activated, this, [tabs]() {
    QWidget *page = tabs->currentWidget();
    if (!page) return;
    const auto edits = page->findChildren<QLineEdit*>();
    for (QLineEdit *edit : edits) {
      if (edit->placeholderText().contains("Search", Qt::CaseInsensitive)) {
        edit->setFocus(); edit->selectAll(); return;
      }
    }
  });

  for (int tabIndex = 0; tabIndex < 9; ++tabIndex) {
    auto *tabShortcut = new QShortcut(QKeySequence(QString("Ctrl+%1").arg(tabIndex + 1)), this);
    tabShortcut->setContext(Qt::WindowShortcut);
    connect(tabShortcut, &QShortcut::activated, this, [tabs, tabIndex]() {
      if (tabs && tabIndex < tabs->count()) tabs->setCurrentIndex(tabIndex);
    });
  }

  auto *exportShortcut = new QShortcut(QKeySequence("Ctrl+E"), this);
  exportShortcut->setContext(Qt::WindowShortcut);
  connect(exportShortcut, &QShortcut::activated, this, [this]() { exportCurrentTableCsv(); });


  auto *refreshShortcut = new QShortcut(QKeySequence("Ctrl+R"), this);
  refreshShortcut->setContext(Qt::WindowShortcut);
  connect(refreshShortcut, &QShortcut::activated, this, [this, tabs]() {
    switch (tabs->currentIndex()) {
      case 0: if(refreshDashboard_) refreshDashboard_(); break;
      case 1: loadStudents(); break;
      case 2: loadRooms(); break;
      case 3: loadAllocations(); break;
      case 4: loadComplaints(); break;
      case 5: loadVisitors(); break;
      case 6: loadLeaveRequests(); break;
      case 7: loadPayments(); break;
      case 8: refreshReports(); break;
      default: break;
    }
  });

  // Dashboard Page
  auto *dashboardPage = new QScrollArea(tabs);
  dashboardPage->setObjectName("dashboardScrollArea");
  dashboardPage->setWidgetResizable(true);
  dashboardPage->setFrameShape(QFrame::NoFrame);
  dashboardPage->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  dashboardPage->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
  auto *dashboardContent = new QWidget;
  auto *dashboardLayout = new QVBoxLayout(dashboardContent);
  dashboardLayout->setContentsMargins(10, 8, 10, 8);
  dashboardLayout->setSpacing(14);
  dashboardPage->setWidget(dashboardContent);

  auto *dashboardHeading = new QLabel("Dashboard Overview", dashboardContent);
  dashboardHeading->setObjectName("dashboardHeading");
  auto *dashboardSubheading = new QLabel("Real-time occupancy rates, student roster, and financial snapshot", dashboardContent);
  dashboardSubheading->setObjectName("appSubtitle");
  auto *dashboardTitleBox = new QVBoxLayout;
  dashboardTitleBox->setSpacing(2);
  dashboardTitleBox->addWidget(dashboardHeading);
  dashboardTitleBox->addWidget(dashboardSubheading);

  auto *dashboardTop = new QHBoxLayout;
  dashboardTop->addLayout(dashboardTitleBox);
  dashboardTop->addStretch();
  auto *dashboardRefresh = new QPushButton("↻  Refresh overview", dashboardContent);
  dashboardRefresh->setObjectName("secondaryAction");
  dashboardRefresh->setCursor(Qt::PointingHandCursor);
  dashboardTop->addWidget(dashboardRefresh);
  dashboardLayout->addLayout(dashboardTop);

  auto *metricGrid = new QGridLayout;
  metricGrid->setSpacing(14);
  metricGrid->setColumnStretch(0, 1);
  metricGrid->setColumnStretch(1, 1);
  metricGrid->setColumnStretch(2, 1);
  metricGrid->setColumnStretch(3, 1);

  auto makeMetricCard = [dashboardContent, metricGrid](int row, int col, int colSpan, const QString &icon, const QString &caption, const QString &initial, const QString &detail, QLabel **valueOut, QLabel **detailOut, bool large = false) {
    auto *card = new QFrame(dashboardContent);
    card->setObjectName(large ? QString("metricCardLarge") : QString("metricCard"));
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(18, 16, 18, 16);
    layout->setSpacing(8);

    auto *captionRow = new QHBoxLayout;
    captionRow->setSpacing(6);
    auto *iconLabel = new QLabel(icon, card);
    iconLabel->setStyleSheet("font-size: 11pt;");
    auto *captionLabel = new QLabel(caption, card);
    captionLabel->setObjectName("metricCaption");
    captionRow->addWidget(iconLabel);
    captionRow->addWidget(captionLabel);
    captionRow->addStretch();

    auto *valueLabel = new QLabel(initial, card);
    valueLabel->setObjectName("metricValue");
    if (large) valueLabel->setStyleSheet("font-size: 30pt; font-weight: 800; color: #60a5fa;");

    auto *detailLabel = new QLabel(detail, card);
    detailLabel->setObjectName("metricDetail");
    detailLabel->setWordWrap(true);

    layout->addLayout(captionRow);
    layout->addWidget(valueLabel);
    layout->addWidget(detailLabel);
    layout->addStretch();
    metricGrid->addWidget(card, row, col, 1, colSpan);
    *valueOut = valueLabel;
    *detailOut = detailLabel;
  };

  QLabel *dashStudentsValue=nullptr, *dashStudentsDetail=nullptr;
  QLabel *dashRoomsValue=nullptr, *dashRoomsDetail=nullptr;
  QLabel *dashOccupancyValue=nullptr, *dashOccupancyDetail=nullptr;
  QLabel *dashPendingValue=nullptr, *dashPendingDetail=nullptr;

  makeMetricCard(0, 0, 1, "👥", "TOTAL STUDENTS", "—", "Loading from database…", &dashStudentsValue, &dashStudentsDetail);
  makeMetricCard(0, 1, 1, "🚪", "ACTIVE ROOMS", "—", "Loading from database…", &dashRoomsValue, &dashRoomsDetail);
  makeMetricCard(0, 2, 2, "🛏️", "BED OCCUPANCY", "—", "Occupied beds / total capacity", &dashOccupancyValue, &dashOccupancyDetail, true);
  makeMetricCard(1, 0, 2, "💳", "PENDING DUES", "—", "Pending and unpaid fee balances", &dashPendingValue, &dashPendingDetail);

  // Quick Actions & System Info Bento Card
  {
    auto *actionCard = new QFrame(dashboardContent);
    actionCard->setObjectName("bentoPanel");
    auto *actionLay = new QVBoxLayout(actionCard);
    actionLay->setContentsMargins(18, 16, 18, 16);
    actionLay->setSpacing(10);

    auto *actionHeader = new QHBoxLayout;
    auto *actionCap = new QLabel("⚡  QUICK ACTIONS", actionCard);
    actionCap->setObjectName("metricCaption");
    actionHeader->addWidget(actionCap);
    actionHeader->addStretch();
    actionLay->addLayout(actionHeader);

    auto *btnRow = new QHBoxLayout;
    btnRow->setSpacing(8);

    auto *qaAddStudent = new QPushButton("+ Add student", actionCard);
    qaAddStudent->setObjectName("primaryAction");
    qaAddStudent->setCursor(Qt::PointingHandCursor);
    connect(qaAddStudent, &QPushButton::clicked, this, [this, tabs]() {
      tabs->setCurrentIndex(1);
      addStudent();
    });

    auto *qaAllocate = new QPushButton("+ Allocate room", actionCard);
    qaAllocate->setObjectName("secondaryAction");
    qaAllocate->setCursor(Qt::PointingHandCursor);
    connect(qaAllocate, &QPushButton::clicked, this, [tabs]() {
      tabs->setCurrentIndex(3);
    });

    auto *qaRecordPay = new QPushButton("+ Record payment", actionCard);
    qaRecordPay->setObjectName("secondaryAction");
    qaRecordPay->setCursor(Qt::PointingHandCursor);
    connect(qaRecordPay, &QPushButton::clicked, this, [this, tabs]() {
      tabs->setCurrentIndex(7);
      recordPayment();
    });

    auto *qaComplaint = new QPushButton("+ Submit complaint", actionCard);
    qaComplaint->setObjectName("secondaryAction");
    qaComplaint->setCursor(Qt::PointingHandCursor);
    connect(qaComplaint, &QPushButton::clicked, this, [this, tabs]() {
      tabs->setCurrentIndex(4);
      addComplaint();
    });

    btnRow->addWidget(qaAddStudent);
    btnRow->addWidget(qaAllocate);
    btnRow->addWidget(qaRecordPay);
    btnRow->addWidget(qaComplaint);
    actionLay->addLayout(btnRow);

    auto *hint = new QLabel("⌨️  Shortcuts: <b>Ctrl+F</b> Search • <b>Ctrl+R</b> Refresh • <b>Ctrl+E</b> Export CSV • <b>Ctrl+1..9</b> Tabs • <b>F1</b> Help", actionCard);
    hint->setObjectName("metricDetail");
    hint->setWordWrap(true);
    actionLay->addWidget(hint);

    metricGrid->addWidget(actionCard, 1, 2, 1, 2);
  }

  // Charts row: Occupancy donut + Revenue bar
  auto *chartsRow = new QHBoxLayout;
  chartsRow->setSpacing(14);

  auto *donutCard = new QFrame(dashboardContent);
  donutCard->setObjectName("bentoPanel");
  auto *donutLay = new QVBoxLayout(donutCard);
  donutLay->setContentsMargins(16, 12, 16, 12);
  donutLay->setSpacing(6);
  auto *donutCaption = new QLabel("🛏️  BED OCCUPANCY BREAKDOWN", donutCard);
  donutCaption->setObjectName("metricCaption");
  donutLay->addWidget(donutCaption);
  occupancyDonut_ = new OccupancyDonutWidget(donutCard);
  occupancyDonut_->setMinimumHeight(180);
  donutLay->addWidget(occupancyDonut_, 1);
  chartsRow->addWidget(donutCard, 1);

  auto *barCard = new QFrame(dashboardContent);
  barCard->setObjectName("bentoPanel");
  auto *barLay = new QVBoxLayout(barCard);
  barLay->setContentsMargins(16, 12, 16, 12);
  barLay->setSpacing(6);
  auto *barCaption = new QLabel("💰  FEE COLLECTION OVERVIEW", barCard);
  barCaption->setObjectName("metricCaption");
  barLay->addWidget(barCaption);
  revenueBar_ = new RevenueBarWidget(barCard);
  revenueBar_->setMinimumHeight(180);
  barLay->addWidget(revenueBar_, 1);
  chartsRow->addWidget(barCard, 1);

  // Complaint Resolution Donut Card
  auto *compCard = new QFrame(dashboardContent);
  compCard->setObjectName("bentoPanel");
  auto *compLay = new QVBoxLayout(compCard);
  compLay->setContentsMargins(16, 12, 16, 12);
  compLay->setSpacing(6);
  auto *compCaption = new QLabel("🛠️  COMPLAINT RESOLUTION", compCard);
  compCaption->setObjectName("metricCaption");
  compLay->addWidget(compCaption);
  complaintDonut_ = new ComplaintDonutWidget(compCard);
  complaintDonut_->setMinimumHeight(180);
  compLay->addWidget(complaintDonut_, 1);
  chartsRow->addWidget(compCard, 1);

  // Mess Menu Quick Card
  auto *messCard = new QFrame(dashboardContent);
  messCard->setObjectName("bentoPanel");
  auto *messLay = new QVBoxLayout(messCard);
  messLay->setContentsMargins(16, 12, 16, 12);
  messLay->setSpacing(8);
  auto *messCaption = new QLabel("🍽️  MESS MENU PLANNER", messCard);
  messCaption->setObjectName("metricCaption");
  auto *messHint = new QLabel("Plan and manage the weekly dining menu for all hostel residents.", messCard);
  messHint->setObjectName("metricDetail");
  messHint->setWordWrap(true);
  auto *messBtn = new QPushButton("🍽️  Open Mess Menu Planner", messCard);
  messBtn->setObjectName("secondaryAction");
  messBtn->setCursor(Qt::PointingHandCursor);
  connect(messBtn, &QPushButton::clicked, this, [this] { showMessMenuPlanner(); });
  messLay->addWidget(messCaption);
  messLay->addWidget(messHint);
  messLay->addStretch(1);
  messLay->addWidget(messBtn);
  chartsRow->addWidget(messCard, 1);

  dashboardLayout->addLayout(metricGrid);
  dashboardLayout->addLayout(chartsRow);
  dashboardLayout->addStretch(1);
  tabs->addTab(dashboardPage, "Dashboard");

  refreshDashboard_ = [this,dashStudentsValue,dashStudentsDetail,dashRoomsValue,dashRoomsDetail,dashOccupancyValue,dashOccupancyDetail,dashPendingValue,dashPendingDetail]() {
    auto setUnavailable=[](QLabel *value,QLabel *detail,const QString &why){ value->setText("—"); detail->setText(why); };
    QString error;
    const bool connected=withDb([&](sql::Connection &c) {
      auto scalar=[&](const QString &query,const QString &column)->QString { std::unique_ptr<sql::Statement> st(c.createStatement()); std::unique_ptr<sql::ResultSet> rs(st->executeQuery(utf8(query))); if(!rs->next()) return QString("0"); return qstr(rs->getString(utf8(column))); };
      try { const QString total=scalar("SELECT COUNT(*) AS value FROM active_students","value"); dashStudentsValue->setText(total); dashStudentsDetail->setText("Current active residents"); } catch(const sql::SQLException &) { setUnavailable(dashStudentsValue,dashStudentsDetail,"Students table unavailable"); }
      try { const QString total=scalar("SELECT COUNT(*) AS value FROM rooms WHERE is_active=TRUE","value"); dashRoomsValue->setText(total); dashRoomsDetail->setText("Currently active rooms"); } catch(const sql::SQLException &) { setUnavailable(dashRoomsValue,dashRoomsDetail,"Room data unavailable"); }
      try { std::unique_ptr<sql::Statement> st(c.createStatement()); std::unique_ptr<sql::ResultSet> rs(st->executeQuery("SELECT COALESCE(SUM(capacity),0) AS capacity, COALESCE(SUM(occupied_beds),0) AS occupied FROM rooms WHERE is_active=TRUE")); if(rs->next()){ const auto capacity=rs->getUInt64("capacity"), occupied=rs->getUInt64("occupied"); dashOccupancyValue->setText(capacity?QString::number(100.0*double(occupied)/double(capacity),'f',1)+"%":"0%"); dashOccupancyDetail->setText(QString("%1 of %2 beds occupied").arg(occupied).arg(capacity)); if(occupancyDonut_) occupancyDonut_->setData(static_cast<int>(capacity), static_cast<int>(occupied)); } } catch(const sql::SQLException &) { setUnavailable(dashOccupancyValue,dashOccupancyDetail,"Occupancy data unavailable"); }
      try { std::unique_ptr<sql::Statement> st(c.createStatement()); std::unique_ptr<sql::ResultSet> rs(st->executeQuery("SELECT COALESCE((SELECT SUM(amount) FROM payments WHERE UPPER(status) IN ('COMPLETED','PAID')),0) AS paid, COALESCE((SELECT SUM(GREATEST(fc.amount-COALESCE(pa.applied,0),0)) FROM fee_charges fc LEFT JOIN (SELECT a.charge_id, SUM(a.amount_applied) AS applied FROM payment_allocations a JOIN payments p ON p.payment_id=a.payment_id AND UPPER(p.status) IN ('COMPLETED','PAID') GROUP BY a.charge_id) pa ON pa.charge_id=fc.charge_id WHERE fc.status='OPEN'),0) AS pending")); if(rs->next()) { const double paid=rs->getDouble("paid"); const double pending=rs->getDouble("pending"); dashPendingValue->setText(QString::number(pending,'f',2)); dashPendingDetail->setText("Outstanding fee balance · database currency"); if(revenueBar_) revenueBar_->setData(paid, pending); } } catch(const sql::SQLException &) { setUnavailable(dashPendingValue,dashPendingDetail,"Fee balance data unavailable"); }
      try {
        std::unique_ptr<sql::Statement> st(c.createStatement());
        std::unique_ptr<sql::ResultSet> rs(st->executeQuery("SELECT status, COUNT(*) AS cnt FROM complaints WHERE student_id IN (SELECT student_id FROM active_students) GROUP BY status"));
        int compPend = 0, compProg = 0, compRes = 0, compTot = 0;
        while (rs->next()) {
          QString stStr = qstr(rs->getString("status")).toUpper();
          int cnt = rs->getInt("cnt");
          compTot += cnt;
          if (stStr == "SUBMITTED" || stStr == "PENDING" || stStr == "OPEN") compPend += cnt;
          else if (stStr == "IN_PROGRESS") compProg += cnt;
          else if (stStr == "RESOLVED" || stStr == "CLOSED") compRes += cnt;
        }
        if (complaintDonut_) complaintDonut_->setData(compPend, compProg, compRes, compTot);
      } catch(...) {}
      updateAlertBadge();
    },&error);
    if(!connected){setUnavailable(dashStudentsValue,dashStudentsDetail,"Database connection unavailable"); setUnavailable(dashRoomsValue,dashRoomsDetail,"Database connection unavailable"); setUnavailable(dashOccupancyValue,dashOccupancyDetail,"Database connection unavailable"); setUnavailable(dashPendingValue,dashPendingDetail,"Database connection unavailable"); statusLabel_->setText("▲ MySQL disconnected: "+error); statusLabel_->setObjectName("connectionStatusError");}
    else { statusLabel_->setText("● MySQL Connected"); statusLabel_->setObjectName("connectionStatus"); }
  };
  connect(dashboardRefresh, &QPushButton::clicked, this, refreshDashboard_);

  // Tab 1: Students Directory
  auto *studentPage = new QWidget(tabs);
  auto *sl = new QVBoxLayout(studentPage);
  sl->setSpacing(10);
  auto *sbar = new QHBoxLayout;
  sbar->setSpacing(8);
  auto *sadd = new QPushButton("+ Add student", studentPage);
  sadd->setObjectName("primaryAction");
  sadd->setCursor(Qt::PointingHandCursor);
  auto *sedit = new QPushButton("Edit selected", studentPage);
  sedit->setObjectName("secondaryAction");
  sedit->setCursor(Qt::PointingHandCursor);
  auto *sdeactivate = new QPushButton("Deactivate Student", studentPage);
  sdeactivate->setObjectName("dangerAction");
  sdeactivate->setCursor(Qt::PointingHandCursor);
  auto *srefresh = new QPushButton("↻ Refresh", studentPage);
  srefresh->setObjectName("ghostAction");
  srefresh->setCursor(Qt::PointingHandCursor);
  auto *sImportCsv = new QPushButton("📂  Import CSV", studentPage);
  sImportCsv->setObjectName("secondaryAction");
  sImportCsv->setToolTip("Bulk-import students from a CSV file");
  sImportCsv->setCursor(Qt::PointingHandCursor);
  auto *sGatePass = new QPushButton("🪪  Gate Pass", studentPage);
  sGatePass->setObjectName("secondaryAction");
  sGatePass->setToolTip("Print a hostel gate pass for the selected student");
  sGatePass->setCursor(Qt::PointingHandCursor);
  auto *sNoDues = new QPushButton("📜  No-Dues Cert", studentPage);
  sNoDues->setObjectName("secondaryAction");
  sNoDues->setToolTip("Print a No-Dues Clearance Certificate for the selected student");
  sNoDues->setCursor(Qt::PointingHandCursor);
  auto *sPhoto = new QPushButton("📷  Photo/ID", studentPage);
  sPhoto->setObjectName("secondaryAction");
  sPhoto->setToolTip("Upload or view student profile photo");
  sPhoto->setCursor(Qt::PointingHandCursor);
  studentSearch_ = new QLineEdit(studentPage);
  studentSearch_->setPlaceholderText("🔍  Search students by name, USN, phone, department…");
  studentSearch_->setClearButtonEnabled(true);
  studentSearch_->setMinimumWidth(240);

  sbar->addWidget(sadd); sbar->addWidget(sedit); sbar->addWidget(sdeactivate); sbar->addWidget(srefresh);
  sbar->addWidget(sImportCsv); sbar->addWidget(sGatePass); sbar->addWidget(sNoDues); sbar->addWidget(sPhoto);
  sbar->addStretch(1);
  sbar->addWidget(studentSearch_);

  connect(sImportCsv, &QPushButton::clicked, this, [this] { importStudentsCsv(); });
  connect(sGatePass, &QPushButton::clicked, this, [this] { exportStudentGatePass(); });
  connect(sNoDues, &QPushButton::clicked, this, [this] { exportStudentNoDuesCertificate(); });
  connect(sPhoto, &QPushButton::clicked, this, [this] { manageStudentPhoto(); });

  studentsTable_ = new QTableWidget(studentPage);
  setupTable(studentsTable_, {"ID", "Full Name", "USN", "Phone", "Department", "Semester", "Status"});
  studentsTable_->setColumnHidden(0, true);
  sl->addLayout(sbar);
  sl->addWidget(studentsTable_, 1);
  tabs->addTab(studentPage, "Students");

  // Tab 2: Rooms & Beds
  auto *roomPage = new QWidget(tabs);
  auto *rl = new QVBoxLayout(roomPage);
  rl->setSpacing(10);
  auto *rbar = new QHBoxLayout;
  rbar->setSpacing(8);
  auto *radd = new QPushButton("+ Add room", roomPage);
  radd->setObjectName("primaryAction");
  radd->setCursor(Qt::PointingHandCursor);
  auto *redit = new QPushButton("Edit selected", roomPage);
  redit->setObjectName("secondaryAction");
  redit->setCursor(Qt::PointingHandCursor);
  auto *rdel = new QPushButton("Delete", roomPage);
  rdel->setObjectName("dangerAction");
  rdel->setCursor(Qt::PointingHandCursor);
  auto *rrefresh = new QPushButton("↻ Refresh", roomPage);
  rrefresh->setObjectName("ghostAction");
  rrefresh->setCursor(Qt::PointingHandCursor);
  auto *rBedLayout = new QPushButton("🗂️  Bed Layout View", roomPage);
  rBedLayout->setObjectName("secondaryAction");
  rBedLayout->setToolTip("Visual interactive bed and floor plan matrix");
  rBedLayout->setCursor(Qt::PointingHandCursor);
  connect(rBedLayout, &QPushButton::clicked, this, [this] { showVisualBedLayout(); });
  roomSearch_ = new QLineEdit(roomPage);
  roomSearch_->setPlaceholderText("🔍  Search rooms by room number, block, floor, type, status…");
  roomSearch_->setClearButtonEnabled(true);
  roomSearch_->setMinimumWidth(240);

  rbar->addWidget(radd); rbar->addWidget(redit); rbar->addWidget(rdel); rbar->addWidget(rrefresh);
  rbar->addWidget(rBedLayout);
  rbar->addStretch(1);
  rbar->addWidget(roomSearch_);

  roomsTable_ = new QTableWidget(roomPage);
  setupTable(roomsTable_, {"ID", "Room", "Block", "Floor", "Type", "Capacity", "Occupied", "Monthly Fee", "Status", "Occupancy %"});
  roomsTable_->setColumnHidden(0, true);
  rl->addLayout(rbar);
  rl->addWidget(roomsTable_, 1);
  tabs->addTab(roomPage, "Rooms");

  // Tab 3: Room Allocation
  auto *allocationPage = new QWidget(tabs);
  auto *al = new QVBoxLayout(allocationPage);
  al->setSpacing(12);

  auto *allocationFormBox = new QFrame(allocationPage);
  allocationFormBox->setObjectName("metricCard");
  auto *afLayout = new QHBoxLayout(allocationFormBox);
  afLayout->setContentsMargins(16, 12, 16, 12);
  afLayout->setSpacing(16);

  allocationStudent_ = new QComboBox(allocationFormBox);
  allocationStudent_->setMinimumWidth(240);
  allocationRoom_ = new QComboBox(allocationFormBox);
  allocationRoom_->setMinimumWidth(240);
  allocationDate_ = new QDateEdit(QDate::currentDate(), allocationFormBox);
  allocationDate_->setCalendarPopup(true);
  allocationNotes_ = lineEdit(allocationFormBox, "Optional notes");

  auto *af = new QFormLayout;
  af->setSpacing(8);
  af->addRow("Student", allocationStudent_);
  af->addRow("Available Room", allocationRoom_);
  af->addRow("Allocation Date", allocationDate_);
  af->addRow("Notes", allocationNotes_);
  afLayout->addLayout(af, 1);

  auto *afBtns = new QVBoxLayout;
  afBtns->setSpacing(8);
  auto *allocateButton = new QPushButton("+ Allocate room", allocationFormBox);
  allocateButton->setObjectName("primaryAction");
  allocateButton->setCursor(Qt::PointingHandCursor);
  auto *vacateButton = new QPushButton("Vacate selected", allocationFormBox);
  vacateButton->setObjectName("secondaryAction");
  vacateButton->setCursor(Qt::PointingHandCursor);
  auto *allocationRefresh = new QPushButton("↻ Refresh", allocationFormBox);
  allocationRefresh->setObjectName("ghostAction");
  allocationRefresh->setCursor(Qt::PointingHandCursor);
  afBtns->addWidget(allocateButton);
  afBtns->addWidget(vacateButton);
  afBtns->addWidget(allocationRefresh);
  afLayout->addLayout(afBtns);

  al->addWidget(allocationFormBox);

  allocationSearch_ = new QLineEdit(allocationPage);
  allocationSearch_->setPlaceholderText("🔍  Search allocations by student, USN, room, block, date, status, notes…");
  allocationSearch_->setClearButtonEnabled(true);
  al->addWidget(allocationSearch_);

  allocationsTable_ = new QTableWidget(allocationPage);
  setupTable(allocationsTable_, {"Allocation ID", "Student ID", "Room ID", "Student", "USN", "Room", "Block", "Allocation Date", "Vacated Date", "Status", "Notes"});
  allocationsTable_->setColumnHidden(0, true);
  allocationsTable_->setColumnHidden(1, true);
  allocationsTable_->setColumnHidden(2, true);
  al->addWidget(allocationsTable_, 1);
  tabs->addTab(allocationPage, "Room Allocation");

  // Tab 4: Complaints
  auto *complaintPage = new QWidget(tabs);
  auto *cl = new QVBoxLayout(complaintPage);
  cl->setSpacing(10);
  auto *cbar = new QHBoxLayout;
  cbar->setSpacing(10);
  auto *complaintAdd = new QPushButton("+ Submit complaint", complaintPage);
  complaintAdd->setObjectName("primaryAction");
  complaintAdd->setCursor(Qt::PointingHandCursor);
  auto *complaintStatus = new QPushButton("Update selected status", complaintPage);
  complaintStatus->setObjectName("secondaryAction");
  complaintStatus->setCursor(Qt::PointingHandCursor);
  auto *complaintRefresh = new QPushButton("↻ Refresh", complaintPage);
  complaintRefresh->setObjectName("ghostAction");
  complaintRefresh->setCursor(Qt::PointingHandCursor);
  complaintSearch_ = new QLineEdit(complaintPage);
  complaintSearch_->setPlaceholderText("🔍  Search complaints by student, room, category, priority, status…");
  complaintSearch_->setClearButtonEnabled(true);
  complaintSearch_->setMinimumWidth(280);

  cbar->addWidget(complaintAdd); cbar->addWidget(complaintStatus); cbar->addWidget(complaintRefresh);
  cbar->addStretch(1);
  cbar->addWidget(complaintSearch_);

  complaintsTable_ = new QTableWidget(complaintPage);
  setupTable(complaintsTable_, {"ID", "Student", "USN", "Room", "Category", "Description", "Priority", "Status", "Date", "Resolution"});
  complaintsTable_->setColumnHidden(0, true);
  cl->addLayout(cbar);
  cl->addWidget(complaintsTable_, 1);
  tabs->addTab(complaintPage, "Complaints");

  connect(complaintAdd, &QPushButton::clicked, this, [this]{ addComplaint(); });
  connect(complaintStatus, &QPushButton::clicked, this, [this]{ updateComplaintStatus(); });
  connect(complaintRefresh, &QPushButton::clicked, this, [this]{ loadComplaints(); });
  connect(complaintSearch_, &QLineEdit::textChanged, this, [this](const QString &text){ filterComplaints(text); });

  // Tab 5: Visitors Log
  auto *visitorPage = new QWidget(tabs);
  auto *vl = new QVBoxLayout(visitorPage);
  vl->setSpacing(10);
  auto *vbar = new QHBoxLayout;
  vbar->setSpacing(10);
  auto *visitorAdd = new QPushButton("+ Check in visitor", visitorPage);
  visitorAdd->setObjectName("primaryAction");
  visitorAdd->setCursor(Qt::PointingHandCursor);
  auto *visitorOut = new QPushButton("Check out selected", visitorPage);
  visitorOut->setObjectName("secondaryAction");
  visitorOut->setCursor(Qt::PointingHandCursor);
  auto *visitorRefresh = new QPushButton("↻ Refresh", visitorPage);
  visitorRefresh->setObjectName("ghostAction");
  visitorRefresh->setCursor(Qt::PointingHandCursor);
  visitorSearch_ = new QLineEdit(visitorPage);
  visitorSearch_->setPlaceholderText("🔍  Search visitors by name, phone, student, purpose, dates, status…");
  visitorSearch_->setClearButtonEnabled(true);
  visitorSearch_->setMinimumWidth(280);

  vbar->addWidget(visitorAdd); vbar->addWidget(visitorOut); vbar->addWidget(visitorRefresh);
  vbar->addStretch(1);
  vbar->addWidget(visitorSearch_);

  visitorsTable_ = new QTableWidget(visitorPage);
  setupTable(visitorsTable_, {"Entry ID", "Visitor ID", "Visitor", "Phone", "Student", "USN", "Relationship", "Purpose", "Entry Time", "Exit Time", "Status"});
  visitorsTable_->setColumnHidden(0, true);
  visitorsTable_->setColumnHidden(1, true);
  vl->addLayout(vbar);
  vl->addWidget(visitorsTable_, 1);
  tabs->addTab(visitorPage, "Visitors");

  connect(visitorAdd, &QPushButton::clicked, this, [this]{ registerVisitor(); });
  connect(visitorOut, &QPushButton::clicked, this, [this]{ checkOutVisitor(); });
  connect(visitorRefresh, &QPushButton::clicked, this, [this]{ loadVisitors(); });
  connect(visitorSearch_, &QLineEdit::textChanged, this, [this](const QString &text){ filterVisitors(text); });

  // Tab 6: Leave Requests
  auto *leavePage = new QWidget(tabs);
  auto *ll = new QVBoxLayout(leavePage);
  ll->setSpacing(10);
  auto *lbar = new QHBoxLayout;
  lbar->setSpacing(10);
  auto *leaveAdd = new QPushButton("+ Apply for leave", leavePage);
  leaveAdd->setObjectName("primaryAction");
  leaveAdd->setCursor(Qt::PointingHandCursor);
  auto *leaveReview = new QPushButton("Review selected", leavePage);
  leaveReview->setObjectName("secondaryAction");
  leaveReview->setCursor(Qt::PointingHandCursor);
  auto *leaveRefresh = new QPushButton("↻ Refresh", leavePage);
  leaveRefresh->setObjectName("ghostAction");
  leaveRefresh->setCursor(Qt::PointingHandCursor);
  leaveSearch_ = new QLineEdit(leavePage);
  leaveSearch_->setPlaceholderText("🔍  Search leave requests by student, USN, reason, dates, status…");
  leaveSearch_->setClearButtonEnabled(true);
  leaveSearch_->setMinimumWidth(280);

  lbar->addWidget(leaveAdd); lbar->addWidget(leaveReview); lbar->addWidget(leaveRefresh);
  lbar->addStretch(1);
  lbar->addWidget(leaveSearch_);

  leaveTable_ = new QTableWidget(leavePage);
  setupTable(leaveTable_, {"Leave ID", "Student ID", "Student", "USN", "From", "To", "Reason", "Applied", "Status", "Comment"});
  leaveTable_->setColumnHidden(0, true);
  leaveTable_->setColumnHidden(1, true);
  ll->addLayout(lbar);
  ll->addWidget(leaveTable_, 1);
  tabs->addTab(leavePage, "Leave Requests");

  connect(leaveAdd, &QPushButton::clicked, this, [this]{ applyLeaveRequest(); });
  connect(leaveReview, &QPushButton::clicked, this, [this]{ reviewLeaveRequest(); });
  connect(leaveRefresh, &QPushButton::clicked, this, [this]{ loadLeaveRequests(); });
  connect(leaveSearch_, &QLineEdit::textChanged, this, [this](const QString &text){ filterLeaveRequests(text); });

  // Tab 7: Payments Ledger
  auto *paymentPage = new QWidget(tabs);
  auto *pl = new QVBoxLayout(paymentPage);
  pl->setSpacing(10);
  auto *paymentBar = new QHBoxLayout;
  paymentBar->setSpacing(10);
  paymentStudent_ = new QComboBox(paymentPage);
  paymentStudent_->setMinimumWidth(240);
  paymentSearch_ = new QLineEdit(paymentPage);
  paymentSearch_->setPlaceholderText("🔍  Search payments by student, USN, amount, date, method, type, status, reference…");
  paymentSearch_->setClearButtonEnabled(true);
  auto *paymentAdd = new QPushButton("+ Record payment", paymentPage);
  paymentAdd->setObjectName("primaryAction");
  paymentAdd->setCursor(Qt::PointingHandCursor);
  auto *paymentReceipt = new QPushButton("Print receipt (HTML)", paymentPage);
  paymentReceipt->setObjectName("secondaryAction");
  paymentReceipt->setCursor(Qt::PointingHandCursor);
  auto *paymentStatus = new QPushButton("Update status", paymentPage);
  paymentStatus->setObjectName("secondaryAction");
  paymentStatus->setCursor(Qt::PointingHandCursor);
  auto *paymentRefresh = new QPushButton("↻ Refresh", paymentPage);
  paymentRefresh->setObjectName("ghostAction");
  paymentRefresh->setCursor(Qt::PointingHandCursor);

  paymentBar->addWidget(new QLabel("Student", paymentPage));
  paymentBar->addWidget(paymentStudent_, 1);
  paymentBar->addWidget(paymentAdd);
  paymentBar->addWidget(paymentReceipt);
  paymentBar->addWidget(paymentStatus);
  paymentBar->addWidget(paymentRefresh);

  paymentsTable_ = new QTableWidget(paymentPage);
  setupTable(paymentsTable_, {"Payment ID", "Student ID", "Student", "USN", "Amount", "Date", "Method", "Type", "Status", "Reference", "Remarks"});
  paymentsTable_->setColumnHidden(0, true);
  paymentsTable_->setColumnHidden(1, true);

  pl->addLayout(paymentBar);
  pl->addWidget(paymentSearch_);
  pl->addWidget(paymentsTable_, 1);
  tabs->addTab(paymentPage, "Payments");

  connect(paymentAdd, &QPushButton::clicked, this, [this]{ recordPayment(); });
  connect(paymentReceipt, &QPushButton::clicked, this, [this]{ exportSelectedPaymentReceipt(); });
  connect(paymentStatus, &QPushButton::clicked, this, [this]{ updateSelectedPaymentStatus(); });
  connect(paymentRefresh, &QPushButton::clicked, this, [this]{ loadPayments(); });
  connect(paymentSearch_, &QLineEdit::textChanged, this, [this](const QString &text){ filterPayments(text); });

  // Tab 8: Reports & Insights
  auto *reportsPage = new QWidget(tabs);
  auto *reportLayout = new QVBoxLayout(reportsPage);
  reportLayout->setSpacing(10);
  auto *reportBar = new QHBoxLayout;
  reportBar->setSpacing(10);
  auto *reportExport = new QPushButton("📥  Export report CSV", reportsPage);
  reportExport->setObjectName("primaryAction");
  reportExport->setCursor(Qt::PointingHandCursor);
  auto *reportRefresh = new QPushButton("↻ Refresh reports", reportsPage);
  reportRefresh->setObjectName("ghostAction");
  reportRefresh->setCursor(Qt::PointingHandCursor);

  reportBar->addWidget(reportExport);
  reportBar->addWidget(reportRefresh);
  reportBar->addStretch(1);

  reportsTable_ = new QTableWidget(reportsPage);
  setupTable(reportsTable_, {"Metric", "Value", "Details"});
  reportLayout->addLayout(reportBar);
  reportLayout->addWidget(reportsTable_, 1);
  tabs->addTab(reportsPage, "Reports");

  connect(reportRefresh, &QPushButton::clicked, this, [this]{ refreshReports(); });
  connect(reportExport, &QPushButton::clicked, this, [this]{ exportReportCsv(); });

  // Navigation Setup
  auto *navGroup = new QButtonGroup(sidebar);
  navGroup->setExclusive(true);
  auto addNav = [&](const QString &label, int index, const QString &icon) {
    auto *button = new QPushButton(icon + label, sidebar);
    button->setObjectName("navButton");
    button->setCheckable(true);
    button->setCursor(Qt::PointingHandCursor);
    navGroup->addButton(button, index);
    sideLayout->addWidget(button);
    connect(button, &QPushButton::clicked, this, [tabs, index]() { tabs->setCurrentIndex(index); });
    return button;
  };

  addSection("MAIN");
  auto *navDashboard = addNav("Dashboard", 0, "📊  ");

  addSection("ACCOMMODATION");
  addNav("Students Directory", 1, "👥  ");
  addNav("Rooms & Beds", 2, "🛏️  ");
  addNav("Room Allocation", 3, "🔑  ");

  addSection("OPERATIONS");
  addNav("Service Requests", 4, "🛠️  ");
  addNav("Visitor Log", 5, "📋  ");
  addNav("Leave Requests", 6, "🗓️  ");

  addSection("FINANCE & AUDIT");
  addNav("Payments Ledger", 7, "💳  ");
  addNav("Reports & Insights", 8, "📈  ");

  sideLayout->addStretch(1);

  // Sidebar User Foot
  auto *sideFoot = new QLabel(sidebar);
  sideFoot->setText(session_.isAdmin() ? QStringLiteral("ADMIN") : session_.role);
  sideFoot->setTextFormat(Qt::PlainText);
  sideFoot->setToolTip(session_.username);
  sideFoot->setStyleSheet("padding: 14px 10px 10px 10px; border-top: 1px solid rgba(255, 255, 255, 0.08);");
  sideFoot->setWordWrap(true);
  sideLayout->addWidget(sideFoot);

  auto updateWorkspaceStatus = [this, tabs]() {
    const int index = tabs ? tabs->currentIndex() : -1;
    const QString section = tabs && index >= 0 ? tabs->tabText(index) : QString("Workspace");
    QTableWidget *table = tabs && tabs->currentWidget() ? tabs->currentWidget()->findChild<QTableWidget *>() : nullptr;
    if (!table) {
      statusBar()->showMessage(QString("%1  •  Ready").arg(section));
      return;
    }
    int visibleRows = 0;
    for (int row = 0; row < table->rowCount(); ++row)
      if (!table->isRowHidden(row)) ++visibleRows;
    statusBar()->showMessage(QString("%1  •  %2 row%3 shown").arg(section).arg(visibleRows).arg(visibleRows == 1 ? "" : "s"));
  };

  connect(tabs, &QTabWidget::currentChanged, this, [navGroup, updateWorkspaceStatus](int index) {
    if (auto *b = navGroup->button(index)) b->setChecked(true);
    updateWorkspaceStatus();
  });

  for (QTableWidget *table : findChildren<QTableWidget *>()) {
    auto refreshStatus = [updateWorkspaceStatus]() { updateWorkspaceStatus(); };
    connect(table->model(), &QAbstractItemModel::rowsInserted, this, [refreshStatus](const QModelIndex &, int, int) { refreshStatus(); });
    connect(table->model(), &QAbstractItemModel::rowsRemoved, this, [refreshStatus](const QModelIndex &, int, int) { refreshStatus(); });
    connect(table->model(), &QAbstractItemModel::modelReset, this, refreshStatus);
    connect(table->verticalHeader(), &QHeaderView::sectionResized, this, [refreshStatus](int, int, int) { refreshStatus(); });
  }

  navDashboard->setChecked(true);
  updateWorkspaceStatus();
  workspace->addWidget(sidebar);
  workspace->addWidget(tabs, 1);
  root->addWidget(topPanel);
  root->addLayout(workspace, 1);
  setCentralWidget(central);

  connect(sadd, &QPushButton::clicked, this, [this]{ addStudent(); });
  connect(sedit, &QPushButton::clicked, this, [this]{ editStudent(); });
  connect(sdeactivate, &QPushButton::clicked, this, [this]{ deactivateStudent(); });
  connect(srefresh, &QPushButton::clicked, this, [this]{ loadStudents(); });
  connect(studentSearch_, &QLineEdit::textChanged, this, [this](const QString &text){ filterStudents(text); });

  connect(radd, &QPushButton::clicked, this, [this]{ addRoom(); });
  connect(redit, &QPushButton::clicked, this, [this]{ editRoom(); });
  connect(rdel, &QPushButton::clicked, this, [this]{ deleteRoom(); });
  connect(rrefresh, &QPushButton::clicked, this, [this]{ loadRooms(); });
  connect(roomSearch_, &QLineEdit::textChanged, this, [this](const QString &text){ filterRooms(text); });

  connect(allocateButton, &QPushButton::clicked, this, [this]{ allocateRoom(); });
  connect(vacateButton, &QPushButton::clicked, this, [this]{ vacateAllocation(); });
  connect(allocationRefresh, &QPushButton::clicked, this, [this]{ loadAllocations(); });
  connect(allocationSearch_, &QLineEdit::textChanged, this, [this](const QString &text){ filterAllocations(text); });

  // Normalize all data tables after every page has been constructed. This
  // keeps tables responsive when the window is resized or display scaling is used.
  for (QTableWidget *table : findChildren<QTableWidget *>()) {
    table->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    table->setMinimumHeight(160);
    table->horizontalHeader()->setMinimumSectionSize(72);
    table->horizontalHeader()->setStretchLastSection(true);
    table->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    table->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
  }

  applyRolePermissions();
  refreshDashboard_(); loadStudents(); loadRooms(); loadAllocations(); loadPayments(); loadComplaints(); loadVisitors(); loadLeaveRequests(); refreshReports();
}
bool StarterWindow::requireAdmin(const QString &operation) const {
    QString sessionError;
    if (!currentAccountStillAuthorised(session_, &sessionError)) {
        QMessageBox::warning(const_cast<StarterWindow *>(this), "Session verification failed", sessionError);
        return false;
    }
    if (session_.isAdmin()) return true;
    QMessageBox::warning(const_cast<StarterWindow *>(this), "Permission denied",
                         QString("Only an administrator may %1.").arg(operation));
    return false;
}

bool StarterWindow::requireStaffOrAdmin(const QString &operation) const {
    QString sessionError;
    if (!currentAccountStillAuthorised(session_, &sessionError)) {
        QMessageBox::warning(const_cast<StarterWindow *>(this), "Session verification failed", sessionError);
        return false;
    }
    if (session_.isAdmin() || session_.isWarden()) return true;
    QMessageBox::warning(const_cast<StarterWindow *>(this), "Permission denied",
                         QString("Your account is not authorised to %1.").arg(operation));
    return false;
}

void StarterWindow::applyRolePermissions() {
    // Warden/Teacher can operate day-to-day hostel workflows but cannot manage
    // application accounts, perform backup/restore, or change system security.
    if (session_.isAdmin()) return;
    for (QPushButton *button : findChildren<QPushButton *>()) {
        const QString text = button->text();
        if (text.contains("Manage users", Qt::CaseInsensitive) ||
            text.contains("Backup DB", Qt::CaseInsensitive) ||
            text.contains("Restore DB", Qt::CaseInsensitive) ||
            text.contains("Import students", Qt::CaseInsensitive) ||
            text.contains("SMTP", Qt::CaseInsensitive)) {
            button->setEnabled(false);
            button->setVisible(false);
        }
    }
}



void StarterWindow::handleLogout() {
    const auto answer = QMessageBox::question(
        this, "Log out", "Log out and close the application? You will need to sign in again.",
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes) return;

    // Clear the shared service session as well as this legacy UI's local copy.
    // Closing the last window ends the process; the next launch requires login.
    Session::instance().clear();
    session_ = UserSession{};
    close();
}

void StarterWindow::changeOwnPassword() {
    bool accepted = false;
    const QString currentPassword = QInputDialog::getText(this, "Change my password",
        "Current password:", QLineEdit::Password, QString(), &accepted);
    if (!accepted) return;
    const QString newPassword = QInputDialog::getText(this, "Change my password",
        "New password (at least 12 characters):", QLineEdit::Password, QString(), &accepted);
    if (!accepted) return;
    const QString policyError = AuthDialog::passwordPolicyError(newPassword);
    if (!policyError.isEmpty()) {
        QMessageBox::warning(this, "Password policy", policyError);
        return;
    }
    const QString confirm = QInputDialog::getText(this, "Confirm new password",
        "Enter the new password again:", QLineEdit::Password, QString(), &accepted);
    if (!accepted) return;
    if (newPassword != confirm) {
        QMessageBox::warning(this, "Password mismatch", "The new passwords do not match.");
        return;
    }
    if (newPassword == currentPassword) {
        QMessageBox::warning(this, "Choose a different password", "Your new password must differ from your current password.");
        return;
    }

    QString storedHash;
    QString error;
    const bool loaded = withDb([&](sql::Connection &conn) {
        std::unique_ptr<sql::PreparedStatement> stmt(conn.prepareStatement(
            "SELECT password_hash FROM app_users WHERE user_id = ? AND is_active = TRUE"));
        stmt->setUInt64(1, session_.userId);
        std::unique_ptr<sql::ResultSet> rs(stmt->executeQuery());
        if (rs->next()) storedHash = qstr(rs->getString("password_hash"));
    }, &error);
    if (!loaded) {
        QMessageBox::critical(this, "Password change failed", "Could not verify your account.\n" + error);
        return;
    }
    if (storedHash.isEmpty() || !AuthDialog::verifyPasswordHash(currentPassword, storedHash)) {
        QMessageBox::warning(this, "Password change failed", "The current password is incorrect or the account is inactive.");
        return;
    }
    const QString newHash = AuthDialog::makePasswordHash(newPassword);
    if (newHash.isEmpty()) {
        QMessageBox::critical(this, "Password change failed", "Password hashing failed.");
        return;
    }
    const bool updated = withDb([&](sql::Connection &conn) {
        std::unique_ptr<sql::PreparedStatement> stmt(conn.prepareStatement(
            "UPDATE app_users SET password_hash = ?, recovery_hash = NULL, failed_login_count = 0, locked_until = NULL, password_changed_at = NOW() "
            "WHERE user_id = ? AND is_active = TRUE"));
        stmt->setString(1, utf8(newHash));
        stmt->setUInt64(2, session_.userId);
        if (stmt->executeUpdate() != 1) throw std::runtime_error("No active account was updated.");
    }, &error);
    if (!updated) {
        QMessageBox::critical(this, "Password change failed", error);
    } else {
        QMessageBox::information(this, "Password changed",
            "Your password was changed successfully. For security, sign in again.");
        // Do not keep a privileged window alive after changing credentials.
        Session::instance().clear();
        session_ = UserSession{};
        close();
    }
}

void StarterWindow::manageUsers() {
    if (!requireAdmin("manage application accounts")) return;

    QDialog dialog(this);
    dialog.setWindowTitle("Manage application users");
    dialog.resize(1140, 560);
    auto *layout = new QVBoxLayout(&dialog);
    auto *notice = new QLabel("Create STAFF accounts or change the selected account's role/active status. Passwords are stored as PBKDF2 hashes.", &dialog);
    notice->setStyleSheet("background: rgba(59, 130, 246, 0.1); border: 1px solid rgba(59, 130, 246, 0.25); border-radius: 8px; padding: 10px 14px; color: #93c5fd; font-size: 9pt;");
    notice->setWordWrap(true);
    layout->addWidget(notice);

    auto *table = new QTableWidget(&dialog);
    setupTable(table, {"ID", "Username", "Role", "Active", "Failed logins", "Created"});
    table->setColumnHidden(0, true);
    auto *userSearch = new QLineEdit(&dialog);
    userSearch->setPlaceholderText("🔍  Filter users by username, role, status, or failed logins…");
    userSearch->setClearButtonEnabled(true);
    layout->addWidget(userSearch);
    layout->addWidget(table, 1);
    connect(userSearch, &QLineEdit::textChanged, &dialog, [table](const QString &text) {
        const QString needle = text.trimmed();
        for (int row = 0; row < table->rowCount(); ++row) {
            bool matches = needle.isEmpty();
            for (int col = 1; col < table->columnCount() && !matches; ++col) {
                const auto *item = table->item(row, col);
                matches = item && item->text().contains(needle, Qt::CaseInsensitive);
            }
            table->setRowHidden(row, !matches);
        }
    });

    auto *form = new QFormLayout;
    auto *username = new QLineEdit(&dialog);
    username->setPlaceholderText("4–80 chars: letters, numbers, dot, underscore, hyphen");
    auto *password = new QLineEdit(&dialog);
    password->setEchoMode(QLineEdit::Password);
    password->setPlaceholderText("At least 12 characters");
    auto *role = new QComboBox(&dialog);
    role->addItems({"STAFF", "ADMIN"});
    form->addRow("New username", username);
    form->addRow("Temporary password", password);
    form->addRow("Role", role);
    layout->addLayout(form);

    auto *actions = new QHBoxLayout;
    auto *create = new QPushButton("+ Create account", &dialog);
    create->setObjectName("primaryAction");
    create->setCursor(Qt::PointingHandCursor);
    auto *changeRole = new QPushButton("Change role", &dialog);
    changeRole->setObjectName("secondaryAction");
    changeRole->setCursor(Qt::PointingHandCursor);
    auto *toggleActive = new QPushButton("Activate / deactivate", &dialog);
    toggleActive->setObjectName("secondaryAction");
    toggleActive->setCursor(Qt::PointingHandCursor);
    auto *resetPassword = new QPushButton("Reset password", &dialog);
    resetPassword->setObjectName("secondaryAction");
    resetPassword->setCursor(Qt::PointingHandCursor);
    auto *unlockAccount = new QPushButton("Unlock account", &dialog);
    unlockAccount->setObjectName("secondaryAction");
    unlockAccount->setCursor(Qt::PointingHandCursor);
    auto *refresh = new QPushButton("↻ Refresh", &dialog);
    refresh->setObjectName("ghostAction");
    refresh->setCursor(Qt::PointingHandCursor);
    auto *viewAudit = new QPushButton("📜 View audit", &dialog);
    viewAudit->setObjectName("secondaryAction");
    viewAudit->setCursor(Qt::PointingHandCursor);
    auto *close = new QPushButton("Close", &dialog);
    close->setObjectName("ghostAction");
    close->setCursor(Qt::PointingHandCursor);
    actions->addWidget(create); actions->addWidget(changeRole); actions->addWidget(toggleActive); actions->addWidget(resetPassword); actions->addWidget(unlockAccount);
    actions->addWidget(refresh); actions->addWidget(viewAudit); actions->addStretch(); actions->addWidget(close);
    layout->addLayout(actions);

    auto selectedId = [table]() -> quint64 {
        const int row = table->currentRow();
        if (row < 0 || !table->item(row, 0)) return 0;
        bool ok = false;
        const quint64 id = table->item(row, 0)->text().toULongLong(&ok);
        return ok ? id : 0;
    };

    auto writeAudit = [this](const QString &action, quint64 targetId, const QString &targetUsername, const QString &details) -> bool {
        QString error;
        const bool ok = withDb([&](sql::Connection &conn) {
            std::unique_ptr<sql::PreparedStatement> stmt(conn.prepareStatement(
                "INSERT INTO app_user_audit_log (actor_user_id, actor_username, action, target_user_id, target_username, details) "
                "VALUES (?, ?, ?, ?, ?, ?)"));
            stmt->setUInt64(1, session_.userId);
            stmt->setString(2, utf8(session_.username));
            stmt->setString(3, utf8(action));
            if (targetId) stmt->setUInt64(4, targetId); else stmt->setNull(4, sql::DataType::BIGINT);
            if (targetUsername.isNull()) stmt->setNull(5, sql::DataType::VARCHAR); else stmt->setString(5, utf8(targetUsername));
            stmt->setString(6, utf8(details.left(500)));
            stmt->executeUpdate();
        }, &error);
        if (!ok) QMessageBox::warning(this, "Audit log warning",
            "The account operation may have succeeded, but its audit entry could not be saved. Check that database/admin_account_audit_additive.sql was run and the application DB user has INSERT permission on app_user_audit_log.\n" + error);
        return ok;
    };

    auto *includeInactive = new QCheckBox("Include inactive accounts (administrator)", &dialog);
    layout->addWidget(includeInactive);
    auto reload = [table, includeInactive]() {
        table->setRowCount(0);
        QString error;
        const bool ok = withDb([&](sql::Connection &conn) {
            std::unique_ptr<sql::PreparedStatement> stmt(conn.prepareStatement(
                "SELECT user_id, username, role, is_active, failed_login_count, created_at FROM app_users WHERE is_active=TRUE OR ? ORDER BY user_id"));
            stmt->setBoolean(1, includeInactive->isChecked());
            std::unique_ptr<sql::ResultSet> rs(stmt->executeQuery());
            while (rs->next()) {
                const int row = table->rowCount();
                table->insertRow(row);
                const QStringList values = {
                    QString::number(rs->getUInt64("user_id")),
                    qstr(rs->getString("username")),
                    qstr(rs->getString("role")),
                    rs->getBoolean("is_active") ? "Yes" : "No",
                    QString::number(rs->getUInt("failed_login_count")),
                    qstr(rs->getString("created_at")),
                };
                for (int col = 0; col < values.size(); ++col)
                    table->setItem(row, col, new QTableWidgetItem(values[col]));
            }
        }, &error);
        if (!ok) QMessageBox::critical(table, "User management", "Could not load accounts:\n" + error);
    };

    connect(includeInactive, &QCheckBox::toggled, &dialog, reload);
    connect(refresh, &QPushButton::clicked, &dialog, reload);
    connect(viewAudit, &QPushButton::clicked, &dialog, [this, &dialog]() {
        QDialog auditDialog(&dialog);
        auditDialog.setWindowTitle("Administrative account audit");
        auditDialog.resize(800, 420);
        auto *auditLayout = new QVBoxLayout(&auditDialog);
        auto *auditTable = new QTableWidget(&auditDialog);
        setupTable(auditTable, {"Time", "Actor", "Action", "Target user", "Details"});
        auto *auditActions = new QHBoxLayout;
        auto *exportAudit = new QPushButton("Export audit CSV", &auditDialog);
        auto *closeAudit = new QPushButton("Close", &auditDialog);
        auditActions->addWidget(exportAudit);
        auditActions->addStretch();
        auditActions->addWidget(closeAudit);
        auditLayout->addWidget(auditTable);
        auditLayout->addLayout(auditActions);
        connect(closeAudit, &QPushButton::clicked, &auditDialog, &QDialog::accept);
        connect(exportAudit, &QPushButton::clicked, &auditDialog, [auditTable, &auditDialog]() {
            const QString path = QFileDialog::getSaveFileName(&auditDialog, "Export administrative audit",
                "admin_account_audit.csv", "CSV files (*.csv)");
            if (path.isEmpty()) return;
            QFile file(path);
            if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
                QMessageBox::critical(&auditDialog, "Export failed", "Could not open the selected file for writing.");
                return;
            }
            QTextStream out(&file);
            out.setEncoding(QStringConverter::Utf8);
            auto csv = [](QString value) {
                value.replace("\\", "\\\\");
                value.replace("\"", "\"\"");
                value.replace("\r", " ");
                value.replace("\n", " ");
                return "\"" + value + "\"";
            };
            QStringList headers;
            for (int col = 0; col < auditTable->columnCount(); ++col)
                headers << csv(auditTable->horizontalHeaderItem(col) ? auditTable->horizontalHeaderItem(col)->text() : QString());
            out << headers.join(",") << "\n";
            for (int row = 0; row < auditTable->rowCount(); ++row) {
                QStringList cells;
                for (int col = 0; col < auditTable->columnCount(); ++col)
                    cells << csv(auditTable->item(row, col) ? auditTable->item(row, col)->text() : QString());
                out << cells.join(",") << "\n";
            }
            file.close();
            QMessageBox::information(&auditDialog, "Export complete",
                QString("Exported %1 audit records.").arg(auditTable->rowCount()));
        });
        QString error;
        const bool ok = withDb([&](sql::Connection &conn) {
            std::unique_ptr<sql::PreparedStatement> stmt(conn.prepareStatement(
                "SELECT created_at, actor_username, action, target_username, details FROM app_user_audit_log ORDER BY audit_id DESC LIMIT 500"));
            std::unique_ptr<sql::ResultSet> rs(stmt->executeQuery());
            while (rs->next()) {
                int row = auditTable->rowCount(); auditTable->insertRow(row);
                QStringList values = {qstr(rs->getString("created_at")), qstr(rs->getString("actor_username")),
                    qstr(rs->getString("action")), qstr(rs->getString("target_username")), qstr(rs->getString("details"))};
                for (int col=0; col<values.size(); ++col) auditTable->setItem(row,col,new QTableWidgetItem(values[col]));
            }
        }, &error);
        if (!ok) QMessageBox::critical(&auditDialog, "Audit log", "Could not load audit log. Run the additive audit SQL first.\n" + error);
        auditDialog.exec();
    });

    connect(create, &QPushButton::clicked, &dialog, [&]() {
        const QString name = username->text().trimmed();
        const QString pass = password->text();
        if (name.size() < 4 || name.size() > 80 ||
            name.contains(QRegularExpression("[^A-Za-z0-9_.-]"))) {
            QMessageBox::warning(&dialog, "Invalid username", "Use 4–80 characters: letters, numbers, dot, underscore, or hyphen.");
            return;
        }
        if (pass.size() < 12) {
            QMessageBox::warning(&dialog, "Weak password", "Use a password with at least 12 characters.");
            return;
        }
        const QString hash = AuthDialog::makePasswordHash(pass);
        if (hash.isEmpty()) {
            QMessageBox::critical(&dialog, "Account creation", "Password hashing failed.");
            return;
        }
        QString error;
        const bool ok = withDb([&](sql::Connection &conn) {
            std::unique_ptr<sql::PreparedStatement> stmt(conn.prepareStatement(
                "INSERT INTO app_users (username, password_hash, role, is_active, failed_login_count, locked_until, password_changed_at) "
                "VALUES (?, ?, ?, TRUE, 0, NULL, NOW())"));
            stmt->setString(1, utf8(name));
            stmt->setString(2, utf8(hash));
            stmt->setString(3, utf8(role->currentText()));
            stmt->executeUpdate();
        }, &error);
        if (!ok) QMessageBox::critical(&dialog, "Account creation failed", "Could not create account. Check that the username is unique and the database user has INSERT permission.\n" + error);
        else {
            writeAudit("CREATE_ACCOUNT", 0, name, QString("Created account with role %1").arg(role->currentText()));
            username->clear(); password->clear();
            QMessageBox::information(&dialog, "Account created", "The account was created. Share its password securely with the intended user.");
            reload();
        }
    });
    connect(changeRole, &QPushButton::clicked, &dialog, [&]() {
        const quint64 id = selectedId();
        if (!id) { QMessageBox::information(&dialog, "Select account", "Select an account first."); return; }
        if (id == session_.userId && role->currentText() != "ADMIN") {
            QMessageBox::warning(&dialog, "Not allowed", "You cannot remove your own ADMIN role in this session.");
            return;
        }
        QString error;
        const bool ok = withDb([&](sql::Connection &conn) {
            std::unique_ptr<sql::PreparedStatement> stmt(conn.prepareStatement("UPDATE app_users SET role = ? WHERE user_id = ?"));
            stmt->setString(1, utf8(role->currentText())); stmt->setUInt64(2, id); stmt->executeUpdate();
        }, &error);
        if (!ok) QMessageBox::critical(&dialog, "Role update failed", error);
        else {
            QString targetName = table->item(table->currentRow(), 1) ? table->item(table->currentRow(), 1)->text() : QString();
            writeAudit("CHANGE_ROLE", id, targetName, QString("Set role to %1").arg(role->currentText()));
            reload();
        }
    });
    connect(resetPassword, &QPushButton::clicked, &dialog, [&]() {
        const quint64 id = selectedId();
        if (!id) { QMessageBox::information(&dialog, "Select account", "Select an account first."); return; }
        bool accepted = false;
        const QString first = QInputDialog::getText(&dialog, "Reset account password",
            "Enter a new password (at least 12 characters):", QLineEdit::Password, QString(), &accepted);
        if (!accepted) return;
        const QString policyError = AuthDialog::passwordPolicyError(first);
        if (!policyError.isEmpty()) {
            QMessageBox::warning(&dialog, "Password policy", policyError);
            return;
        }
        const QString second = QInputDialog::getText(&dialog, "Confirm new password",
            "Enter the new password again:", QLineEdit::Password, QString(), &accepted);
        if (!accepted) return;
        if (first != second) {
            QMessageBox::warning(&dialog, "Password mismatch", "The passwords do not match.");
            return;
        }
        const QString hash = AuthDialog::makePasswordHash(first);
        if (hash.isEmpty()) {
            QMessageBox::critical(&dialog, "Password reset", "Password hashing failed.");
            return;
        }
        QString error;
        const bool ok = withDb([&](sql::Connection &conn) {
            std::unique_ptr<sql::PreparedStatement> stmt(conn.prepareStatement(
                "UPDATE app_users SET password_hash = ?, recovery_hash = NULL, failed_login_count = 0, locked_until = NULL, password_changed_at = NOW() WHERE user_id = ?"));
            stmt->setString(1, utf8(hash)); stmt->setUInt64(2, id); stmt->executeUpdate();
        }, &error);
        if (!ok) QMessageBox::critical(&dialog, "Password reset failed", error);
        else {
            QString targetName = table->item(table->currentRow(), 1) ? table->item(table->currentRow(), 1)->text() : QString();
            writeAudit("RESET_PASSWORD", id, targetName, "Administrator reset account password; password not recorded");
            QMessageBox::information(&dialog, "Password reset", "The password was updated. Tell the account holder through a secure channel.");
        }
    });
    connect(unlockAccount, &QPushButton::clicked, &dialog, [&]() {
        const quint64 id = selectedId();
        if (!id) { QMessageBox::information(&dialog, "Select account", "Select an account first."); return; }
        const QString targetName = table->item(table->currentRow(), 1)
            ? table->item(table->currentRow(), 1)->text() : QString();
        if (QMessageBox::question(&dialog, "Unlock account",
                QString("Clear failed-login counters and unlock account '%1'?").arg(targetName))
            != QMessageBox::Yes) return;
        QString error;
        const bool ok = withDb([&](sql::Connection &conn) {
            std::unique_ptr<sql::PreparedStatement> stmt(conn.prepareStatement(
                "UPDATE app_users SET failed_login_count = 0, locked_until = NULL WHERE user_id = ?"));
            stmt->setUInt64(1, id);
            if (stmt->executeUpdate() != 1) throw std::runtime_error("No account was updated.");
        }, &error);
        if (!ok) {
            QMessageBox::critical(&dialog, "Unlock failed", error);
            return;
        }
        writeAudit("UNLOCK_ACCOUNT", id, targetName, "Administrator cleared failed-login counter and lockout");
        reload();
        QMessageBox::information(&dialog, "Account unlocked",
            "The account lockout was cleared. This does not change the account's active/inactive status or password.");
    });
    connect(toggleActive, &QPushButton::clicked, &dialog, [&]() {
        const quint64 id = selectedId();
        if (!id) { QMessageBox::information(&dialog, "Select account", "Select an account first."); return; }
        if (id == session_.userId) {
            QMessageBox::warning(&dialog, "Not allowed", "You cannot deactivate your own account while signed in.");
            return;
        }
        QString error;
        const bool ok = withDb([&](sql::Connection &conn) {
            std::unique_ptr<sql::PreparedStatement> stmt(conn.prepareStatement(
                "UPDATE app_users SET is_active = NOT is_active, failed_login_count = 0, locked_until = NULL WHERE user_id = ? "
                "AND (is_active=FALSE OR NOT EXISTS (SELECT 1 FROM students s JOIN allocations a ON a.student_id=s.student_id "
                "WHERE s.app_user_id=app_users.user_id AND a.status='ACTIVE'))"));
            stmt->setUInt64(1, id);
            if (stmt->executeUpdate()!=1) throw std::runtime_error("Vacate the linked student's active room before deactivation, then refresh and retry.");
        }, &error);
        if (!ok) QMessageBox::critical(&dialog, "Account update failed", error);
        else {
            QString targetName = table->item(table->currentRow(), 1) ? table->item(table->currentRow(), 1)->text() : QString();
            refreshResidentRecords();
            writeAudit("TOGGLE_ACTIVE", id, targetName, "Administrator toggled account active status");
            reload();
        }
    });
    connect(close, &QPushButton::clicked, &dialog, &QDialog::accept);
    reload();
    dialog.exec();
}

void StarterWindow::exportCurrentTableCsv() {
    if (!requireStaffOrAdmin("export administrative data")) return;

    auto *tabs = findChild<QTabWidget *>();
    if (!tabs || !tabs->currentWidget()) {
        QMessageBox::information(this, "Export CSV", "No tab is selected.");
        return;
    }
    auto *table = tabs->currentWidget()->findChild<QTableWidget *>();
    if (!table || table->columnCount() == 0) {
        QMessageBox::information(this, "Export CSV", "The selected tab has no exportable table.");
        return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, "Export current tab", tabs->tabText(tabs->currentIndex()) + ".csv",
        "CSV files (*.csv)");
    if (path.isEmpty()) return;
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::critical(this, "Export CSV", "Could not open the file for writing:\n" + file.errorString());
        return;
    }
    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);
    out << QChar(0xFEFF); // Excel-friendly UTF-8 BOM
    auto writeField = [&out](const QString &value) { out << csvCell(value); };
    // Export the current view: skip hidden/internal columns and rows hidden by live search.
    QList<int> visibleColumns;
    for (int col = 0; col < table->columnCount(); ++col) {
        if (!table->isColumnHidden(col)) visibleColumns.append(col);
    }
    if (visibleColumns.isEmpty()) {
        file.cancelWriting();
        QMessageBox::warning(this, "Export CSV", "The selected table has no visible columns to export.");
        return;
    }
    for (int i = 0; i < visibleColumns.size(); ++i) {
        if (i) out << ',';
        const int col = visibleColumns.at(i);
        writeField(table->horizontalHeaderItem(col) ? table->horizontalHeaderItem(col)->text() : QString());
    }
    out << '\n';
    int exportedRows = 0;
    for (int row = 0; row < table->rowCount(); ++row) {
        if (table->isRowHidden(row)) continue;
        for (int i = 0; i < visibleColumns.size(); ++i) {
            if (i) out << ',';
            const auto *item = table->item(row, visibleColumns.at(i));
            writeField(item ? item->text() : QString());
        }
        out << '\n';
        ++exportedRows;
    }
    out.flush();
    if (out.status() != QTextStream::Ok || !file.commit()) {
        QMessageBox::critical(this, "Export CSV", "The CSV export could not be committed safely:\n" + file.errorString());
        return;
    }
    QMessageBox::information(this, "Export CSV", QString("Exported %1 visible rows to:\n%2").arg(exportedRows).arg(path));
}

void StarterWindow::testConnection() {
 testButton_->setEnabled(false); QString success,error; bool ok=false;
 try { auto cfg=DatabaseConfig::load(); DatabaseManager db(cfg); ok=db.testConnection(&success,&error); } catch(const std::exception &e) { (void)e; error=QStringLiteral("Database connection could not be checked. Please verify configuration and try again."); }
 testButton_->setEnabled(true); if(ok){statusLabel_->setText("Connected successfully."); QMessageBox::information(this,"MySQL connection",success);} else {statusLabel_->setText("Connection test failed."); QMessageBox::critical(this,"MySQL connection failed",error);}
}
void StarterWindow::refreshResidentRecords() {
    loadStudents();
    loadAllocations();
    loadPayments();
    loadComplaints();
    loadVisitors();
    loadLeaveRequests();
    refreshReports();
    updateAlertBadge();
    if (refreshDashboard_) refreshDashboard_();
}

void StarterWindow::loadStudents() {
    if (!requireStaffOrAdmin("view student records")) return;

 QString error; bool ok=withDb([&](sql::Connection &c){ std::unique_ptr<sql::PreparedStatement> st(c.prepareStatement("SELECT student_id, full_name, usn, phone, department, semester, status FROM active_students ORDER BY student_id DESC")); std::unique_ptr<sql::ResultSet> rs(st->executeQuery()); studentsTable_->setRowCount(0); while(rs->next()){int r=studentsTable_->rowCount();studentsTable_->insertRow(r); QString vals[]={qstr(rs->getString("student_id")),qstr(rs->getString("full_name")),qstr(rs->getString("usn")),qstr(rs->getString("phone")),qstr(rs->getString("department")),rs->isNull("semester")?"":qstr(rs->getString("semester")),qstr(rs->getString("status"))}; for(int i=0;i<7;++i)studentsTable_->setItem(r,i,new QTableWidgetItem(vals[i]));}},&error);
 if(!ok && !error.isEmpty()) statusLabel_->setText("Students could not be loaded: "+error);
 styleStatusColumn(studentsTable_, 6);
 filterStudents(studentSearch_ ? studentSearch_->text() : QString());
}
void StarterWindow::loadRooms() {
    if (!requireStaffOrAdmin("view room records")) return;

 QString error; bool ok=withDb([&](sql::Connection &c){std::unique_ptr<sql::PreparedStatement> st(c.prepareStatement("SELECT room_id, room_number, block_name, floor, room_type, capacity, occupied_beds, monthly_fee, status FROM rooms ORDER BY block_name, room_number"));std::unique_ptr<sql::ResultSet> rs(st->executeQuery());roomsTable_->setRowCount(0);while(rs->next()){int r=roomsTable_->rowCount();roomsTable_->insertRow(r);QString capacityText=qstr(rs->getString("capacity")); QString occupiedText=qstr(rs->getString("occupied_beds")); int capacityValue=capacityText.toInt(); int occupiedValue=occupiedText.toInt(); QString occupancy=capacityValue>0?QString::number((100.0*occupiedValue)/capacityValue,'f',1)+"%":"N/A"; QString statusText=qstr(rs->getString("status")); QString vals[]={qstr(rs->getString("room_id")),qstr(rs->getString("room_number")),qstr(rs->getString("block_name")),qstr(rs->getString("floor")),qstr(rs->getString("room_type")),capacityText,occupiedText,qstr(rs->getString("monthly_fee")),statusText,occupancy};for(int i=0;i<10;++i)roomsTable_->setItem(r,i,new QTableWidgetItem(vals[i])); auto *occupancyItem=roomsTable_->item(r,9); occupancyItem->setToolTip(QString("%1 of %2 beds occupied").arg(occupiedValue).arg(capacityValue)); if(capacityValue>0 && occupiedValue>=capacityValue){occupancyItem->setBackground(QColor(248, 215, 218));occupancyItem->setForeground(QColor(132, 32, 41));}else if(occupiedValue>0){occupancyItem->setBackground(QColor(255, 243, 205));occupancyItem->setForeground(QColor(102, 77, 3));}else{occupancyItem->setBackground(QColor(209, 231, 221));occupancyItem->setForeground(QColor(15, 81, 50));} auto *occupancyBar = new QProgressBar(roomsTable_); occupancyBar->setRange(0, 100); occupancyBar->setValue(capacityValue > 0 ? qBound(0, qRound(100.0 * occupiedValue / capacityValue), 100) : 0); occupancyBar->setTextVisible(true); occupancyBar->setFormat(capacityValue > 0 ? "%p%" : "N/A"); occupancyBar->setMinimumHeight(18); occupancyBar->setMaximumHeight(22); occupancyBar->setContentsMargins(3, 1, 3, 1); occupancyBar->setToolTip(occupancyItem->toolTip()); roomsTable_->setCellWidget(r, 9, occupancyBar); auto *statusItem=roomsTable_->item(r,8); statusItem->setToolTip("Room status: "+statusText);}},&error);
 if(!ok && !error.isEmpty())statusLabel_->setText("Rooms could not be loaded: "+error);
 styleStatusColumn(roomsTable_, 8);
 filterRooms(roomSearch_ ? roomSearch_->text() : QString());
}
void StarterWindow::filterRooms(const QString &text) {
 const QString needle=text.trimmed();
 for(int row=0; row<roomsTable_->rowCount(); ++row) {
  bool match=needle.isEmpty();
  for(int col=1; col<roomsTable_->columnCount() && !match; ++col) {
   auto *item=roomsTable_->item(row,col);
   if(item && item->text().contains(needle,Qt::CaseInsensitive)) match=true;
  }
  roomsTable_->setRowHidden(row,!match);
 }
}
void StarterWindow::addStudent() {
    if (!requireStaffOrAdmin("add student records")) return;

    QDialog d(this);
    d.setWindowTitle("Add student");
    QFormLayout form(&d);

    auto *name = lineEdit(&d, "Full name");
    auto *usn = lineEdit(&d, "University/USN number");
    auto *phone = lineEdit(&d, "Phone number");
    auto *email = lineEdit(&d, "Email (optional)");
    auto *dept = lineEdit(&d, "Department");
    auto *gender = new QComboBox(&d);
    gender->addItems({"PREFER_NOT_TO_SAY", "MALE", "FEMALE", "OTHER"});
    auto *dietary = new QComboBox(&d);
    dietary->addItem("Not recorded", "UNSPECIFIED");
    dietary->addItem("Vegetarian", "VEGETARIAN");
    dietary->addItem("Non-vegetarian", "NON_VEGETARIAN");
    auto *semester = new QComboBox(&d);
    for (int sem = StudyYear::firstSemester; sem <= StudyYear::lastSemester; ++sem)
        semester->addItem(QString::number(sem), sem);
    auto *admission = new QDateEdit(QDate::currentDate(), &d);
    admission->setCalendarPopup(true);
    auto *guardian = lineEdit(&d, "Guardian name");
    auto *guardianPhone = lineEdit(&d, "Guardian phone (optional)");

    form.addRow("Full name *", name);
    form.addRow("USN *", usn);
    form.addRow("Phone *", phone);
    form.addRow("Email", email);
    form.addRow("Department *", dept);
    form.addRow("Gender", gender);
    form.addRow("Dietary preference", dietary);
    form.addRow("Semester", semester);
    form.addRow("Admission date", admission);
    form.addRow("Guardian name *", guardian);
    form.addRow("Guardian phone", guardianPhone);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, &d);
    form.addRow(buttons);
    connect(buttons, &QDialogButtonBox::accepted, &d, [&] {
        if (!StudyYear::fromSemester(semester->currentData().toInt())) {
            QMessageBox::warning(&d, "Invalid semester", "Please select a semester from 1 to 8.");
            return;
        }
        const QString message = PersonValidation::student(name->text(), usn->text(), phone->text(), email->text(), dept->text(), guardian->text(), guardianPhone->text());
        if (message.isEmpty()) d.accept();
        else QMessageBox::warning(&d, "Invalid information", message);
    });
    connect(buttons, &QDialogButtonBox::rejected, &d, &QDialog::reject);
    if (d.exec() != QDialog::Accepted) return;
    const QString emailValue = email->text().trimmed();
    QString error;
    const bool ok = withDb([&](sql::Connection &c) {
        std::unique_ptr<sql::PreparedStatement> st(c.prepareStatement(
            "INSERT INTO students (full_name, usn, gender, dietary_preference, phone, email, department, "
            "semester, academic_year, guardian_name, guardian_phone, admission_date, status) "
            "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, 'ACTIVE')"));
        st->setString(1, utf8(name->text().trimmed()));
        st->setString(2, utf8(usn->text().trimmed()));
        st->setString(3, utf8(gender->currentText()));
        st->setString(4, utf8(dietary->currentData().toString()));
        st->setString(5, utf8(phone->text().trimmed()));
        if (emailValue.isEmpty()) st->setNull(6, sql::DataType::VARCHAR);
        else st->setString(6, utf8(emailValue));
        st->setString(7, utf8(dept->text().trimmed()));
        st->setInt(8, semester->currentData().toInt());
        st->setInt(9, StudyYear::fromSemester(semester->currentData().toInt()));
        st->setString(10, utf8(guardian->text().trimmed()));
        if (guardianPhone->text().trimmed().isEmpty()) st->setNull(11, sql::DataType::VARCHAR);
        else st->setString(11, utf8(guardianPhone->text().trimmed()));
        st->setString(12, utf8(admission->date().toString("yyyy-MM-dd")));
        st->executeUpdate();
    }, &error);

    if (!ok && error.contains("MySQL error 1062"))
        QMessageBox::warning(this, "Duplicate USN", "A student with this USN already exists. Please check the USN.");
    else if (!ok) QMessageBox::critical(this, "Could not add student", error);
    else {
        statusLabel_->setText("Student saved.");
        loadStudents();
    }
}
void StarterWindow::filterStudents(const QString &text) {
 const QString needle=text.trimmed();
 for(int row=0; row<studentsTable_->rowCount(); ++row) {
  bool match=needle.isEmpty();
  for(int col=1; col<studentsTable_->columnCount() && !match; ++col) {
   auto *item=studentsTable_->item(row,col);
   if(item && item->text().contains(needle,Qt::CaseInsensitive)) match=true;
  }
  studentsTable_->setRowHidden(row,!match);
 }
}

void StarterWindow::editStudent() {
    if (!requireStaffOrAdmin("edit student records")) return;

    const int row = studentsTable_->currentRow();
    if (row < 0) {
        QMessageBox::information(this, "Select a student", "Select a student row first.");
        return;
    }

    const QString id = studentsTable_->item(row, 0)->text();
    const QString currentName = studentsTable_->item(row, 1)->text();
    const QString currentUsn = studentsTable_->item(row, 2)->text();
    const QString currentPhone = studentsTable_->item(row, 3)->text();
    const QString currentDepartment = studentsTable_->item(row, 4)->text();
    const int currentSemester = studentsTable_->item(row, 5)->text().toInt();
    const QString currentStatus = studentsTable_->item(row, 6)->text();

    QString currentGuardian, currentGuardianPhone;
    QString currentDietaryPreference = "UNSPECIFIED";
    QString preferenceError;
    const bool preferenceLoaded = withDb([&](sql::Connection &c) {
        std::unique_ptr<sql::PreparedStatement> st(c.prepareStatement(
            "SELECT dietary_preference, guardian_name, guardian_phone FROM active_students WHERE student_id = ?"));
        st->setUInt64(1, static_cast<uint64_t>(id.toULongLong()));
        std::unique_ptr<sql::ResultSet> rs(st->executeQuery());
        if (!rs->next()) throw std::runtime_error("Student is no longer active.");
        currentDietaryPreference = qstr(rs->getString("dietary_preference"));
        if (!rs->isNull("guardian_name")) currentGuardian = qstr(rs->getString("guardian_name"));
        if (!rs->isNull("guardian_phone")) currentGuardianPhone = qstr(rs->getString("guardian_phone"));
    }, &preferenceError);
    if (!preferenceLoaded) {
        QMessageBox::critical(this, "Could not load student", preferenceError);
        return;
    }

    QDialog d(this);
    d.setWindowTitle("Edit student");
    QFormLayout form(&d);
    auto *name = lineEdit(&d);
    name->setText(currentName);
    auto *usn = lineEdit(&d);
    usn->setText(currentUsn);
    usn->setReadOnly(true);
    auto *phone = lineEdit(&d);
    phone->setText(currentPhone);
    auto *department = lineEdit(&d);
    department->setText(currentDepartment);
    auto *semester = new QComboBox(&d);
    for (int sem = StudyYear::firstSemester; sem <= StudyYear::lastSemester; ++sem)
        semester->addItem(QString::number(sem), sem);
    semester->setPlaceholderText("Select semester");
    semester->setCurrentIndex(semester->findData(currentSemester));
    auto *guardian = lineEdit(&d, "Guardian name");
    guardian->setText(currentGuardian);
    auto *guardianPhone = lineEdit(&d, "Guardian phone (optional)");
    guardianPhone->setText(currentGuardianPhone);
    auto *status = new QComboBox(&d);
    status->addItems({"ACTIVE", "INACTIVE", "GRADUATED"});
    const int statusIndex = status->findText(currentStatus);
    if (statusIndex >= 0) status->setCurrentIndex(statusIndex);
    auto *dietary = new QComboBox(&d);
    dietary->addItem("Not recorded", "UNSPECIFIED");
    dietary->addItem("Vegetarian", "VEGETARIAN");
    dietary->addItem("Non-vegetarian", "NON_VEGETARIAN");
    const int dietaryIndex = dietary->findData(currentDietaryPreference);
    if (dietaryIndex >= 0) dietary->setCurrentIndex(dietaryIndex);

    form.addRow("Full name *", name);
    form.addRow("USN (cannot be changed)", usn);
    form.addRow("Phone *", phone);
    form.addRow("Department *", department);
    form.addRow("Guardian name *", guardian);
    form.addRow("Guardian phone", guardianPhone);
    form.addRow("Semester", semester);
    form.addRow("Status", status);
    form.addRow("Dietary preference", dietary);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, &d);
    form.addRow(buttons);
    connect(buttons, &QDialogButtonBox::accepted, &d, [&] {
        if (!StudyYear::fromSemester(semester->currentData().toInt())) {
            QMessageBox::warning(&d, "Invalid semester", "Please select a semester from 1 to 8.");
            return;
        }
        const QString message = PersonValidation::student(name->text(), usn->text(), phone->text(), {}, department->text(), guardian->text(), guardianPhone->text());
        if (message.isEmpty()) d.accept();
        else QMessageBox::warning(&d, "Invalid information", message);
    });
    connect(buttons, &QDialogButtonBox::rejected, &d, &QDialog::reject);
    if (d.exec() != QDialog::Accepted) return;
    QString error;
    const bool ok = withDb([&](sql::Connection &c) {
        std::unique_ptr<sql::PreparedStatement> st(c.prepareStatement(
            "UPDATE students SET full_name = ?, phone = ?, department = ?, semester = ?, "
            "status = ?, dietary_preference = ?, academic_year=?, guardian_name=?, guardian_phone=? WHERE student_id = ? "
            "AND (? = 'ACTIVE' OR NOT EXISTS (SELECT 1 FROM allocations a WHERE a.student_id=students.student_id AND a.status='ACTIVE'))"));
        st->setString(1, utf8(name->text().trimmed()));
        st->setString(2, utf8(phone->text().trimmed()));
        st->setString(3, utf8(department->text().trimmed()));
        st->setInt(4, semester->currentData().toInt());
        st->setString(5, utf8(status->currentText()));
        st->setString(6, utf8(dietary->currentData().toString()));
        st->setInt(7, StudyYear::fromSemester(semester->currentData().toInt()));
        st->setString(8, utf8(guardian->text().trimmed()));
        if (guardianPhone->text().trimmed().isEmpty()) st->setNull(9, sql::DataType::VARCHAR);
        else st->setString(9, utf8(guardianPhone->text().trimmed()));
        st->setUInt64(10, id.toULongLong());
        st->setString(11, utf8(status->currentText()));
        const int changed = st->executeUpdate();
        if (!changed && status->currentText() != "ACTIVE")
            throw std::runtime_error("Vacate the active room allocation before changing the student status, then refresh and retry.");
    }, &error);

    if (!ok) QMessageBox::critical(this, "Could not update student", error);
    else {
        statusLabel_->setText("Student updated.");
        refreshResidentRecords();
    }
}

void StarterWindow::deactivateStudent() {
    if (!requireStaffOrAdmin("deactivate student records")) return;
    const int row = studentsTable_->currentRow();
    if (row < 0) {
        QMessageBox::information(this, "Select a student", "Select a student row first.");
        return;
    }
    const auto id = studentsTable_->item(row, 0)->text().toULongLong();
    const QString name = studentsTable_->item(row, 1)->text();
    if (QMessageBox::question(this, "Deactivate student",
            QString("Deactivate %1? Their linked records will be retained.").arg(name),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) return;
    QString error;
    if (!withDb([&](sql::Connection &c) {
        std::unique_ptr<sql::PreparedStatement> st(c.prepareStatement(
            "UPDATE students SET status='INACTIVE' WHERE student_id=? AND status='ACTIVE' "
            "AND NOT EXISTS (SELECT 1 FROM allocations a WHERE a.student_id=students.student_id AND a.status='ACTIVE')"));
        st->setUInt64(1, id);
        if (st->executeUpdate() != 1)
            throw std::runtime_error("Vacate any active room allocation first. If the student is already inactive, refresh the list.");
    }, &error)) {
        QMessageBox::warning(this, "Could not deactivate student", error);
        return;
    }
    refreshResidentRecords();
    statusLabel_->setText("Student deactivated. Linked history retained.");
}
void StarterWindow::addRoom() {
 if (!requireStaffOrAdmin("add rooms")) return;
 QDialog d(this);d.setWindowTitle("Add room");QFormLayout form(&d);auto *number=lineEdit(&d,"Room number");auto *block=lineEdit(&d,"Block name");auto *floor=new QSpinBox(&d);floor->setRange(-2,100);auto *type=new QComboBox(&d);type->addItems({"SINGLE","DOUBLE","TRIPLE","FOUR_SHARING"});auto *capacity=new QSpinBox(&d);capacity->setRange(1,20);capacity->setValue(2);auto *fee=new QDoubleSpinBox(&d);fee->setRange(0,10000000);fee->setDecimals(2);fee->setPrefix("₹ ");auto *notes=lineEdit(&d,"Optional notes");form.addRow("Room number *",number);form.addRow("Block *",block);form.addRow("Floor",floor);form.addRow("Room type",type);form.addRow("Capacity",capacity);form.addRow("Monthly fee",fee);form.addRow("Notes",notes);auto *buttons=new QDialogButtonBox(QDialogButtonBox::Save|QDialogButtonBox::Cancel,&d);form.addRow(buttons);connect(buttons,&QDialogButtonBox::accepted,&d,&QDialog::accept);connect(buttons,&QDialogButtonBox::rejected,&d,&QDialog::reject);if(d.exec()!=QDialog::Accepted)return;if(number->text().trimmed().isEmpty()||block->text().trimmed().isEmpty()){QMessageBox::warning(this,"Missing information","Room number and block are required.");return;}
 QString error;bool ok=withDb([&](sql::Connection &c){std::unique_ptr<sql::PreparedStatement> st(c.prepareStatement("INSERT INTO rooms (room_number, block_name, floor, room_type, capacity, occupied_beds, monthly_fee, status, is_active, notes) VALUES (?, ?, ?, ?, ?, 0, ?, 'AVAILABLE', TRUE, ?)"));st->setString(1,utf8(number->text().trimmed()));st->setString(2,utf8(block->text().trimmed()));st->setInt(3,floor->value());st->setString(4,utf8(type->currentText()));st->setInt(5,capacity->value());st->setDouble(6,fee->value());if(notes->text().trimmed().isEmpty())st->setNull(7,sql::DataType::VARCHAR);else st->setString(7,utf8(notes->text().trimmed()));st->executeUpdate();},&error);if(!ok)QMessageBox::critical(this,"Could not add room",error);else{statusLabel_->setText("Room saved.");loadRooms();}
}
void StarterWindow::editRoom() {
 if (!requireStaffOrAdmin("edit rooms")) return;
 int r=roomsTable_->currentRow(); if(r<0){QMessageBox::information(this,"Select a room","Select a room row first.");return;}
 const QString id=roomsTable_->item(r,0)->text(); QDialog d(this); d.setWindowTitle("Edit room"); QFormLayout form(&d);
 auto *number=lineEdit(&d);number->setText(roomsTable_->item(r,1)->text());auto *block=lineEdit(&d);block->setText(roomsTable_->item(r,2)->text());auto *floor=new QSpinBox(&d);floor->setRange(-2,100);floor->setValue(roomsTable_->item(r,3)->text().toInt());auto *type=new QComboBox(&d);type->addItems({"SINGLE","DOUBLE","TRIPLE","FOUR_SHARING"});int ti=type->findText(roomsTable_->item(r,4)->text());if(ti>=0)type->setCurrentIndex(ti);auto *capacity=new QSpinBox(&d);capacity->setRange(1,20);capacity->setValue(roomsTable_->item(r,5)->text().toInt());auto *fee=new QDoubleSpinBox(&d);fee->setRange(0,10000000);fee->setDecimals(2);fee->setPrefix("₹ ");fee->setValue(roomsTable_->item(r,7)->text().toDouble());auto *status=new QComboBox(&d);status->addItems({"AVAILABLE","FULL","MAINTENANCE"});int si=status->findText(roomsTable_->item(r,8)->text());if(si>=0)status->setCurrentIndex(si);
 form.addRow("Room number *",number);form.addRow("Block *",block);form.addRow("Floor",floor);form.addRow("Room type",type);form.addRow("Capacity",capacity);form.addRow("Monthly fee",fee);form.addRow("Status",status);auto *buttons=new QDialogButtonBox(QDialogButtonBox::Save|QDialogButtonBox::Cancel,&d);form.addRow(buttons);connect(buttons,&QDialogButtonBox::accepted,&d,&QDialog::accept);connect(buttons,&QDialogButtonBox::rejected,&d,&QDialog::reject);if(d.exec()!=QDialog::Accepted)return;
 if(number->text().trimmed().isEmpty()||block->text().trimmed().isEmpty()){QMessageBox::warning(this,"Missing information","Room number and block are required.");return;}if(capacity->value()<roomsTable_->item(r,6)->text().toInt()){QMessageBox::warning(this,"Capacity too low","Capacity cannot be lower than the current occupied bed count.");return;}
 QString error;bool ok=withDb([&](sql::Connection &c){std::unique_ptr<sql::PreparedStatement> st(c.prepareStatement("UPDATE rooms SET room_number=?,block_name=?,floor=?,room_type=?,capacity=?,monthly_fee=?,status=CASE WHEN ?='MAINTENANCE' THEN 'MAINTENANCE' WHEN occupied_beds>=? THEN 'FULL' ELSE 'AVAILABLE' END WHERE room_id=?"));st->setString(1,utf8(number->text().trimmed()));st->setString(2,utf8(block->text().trimmed()));st->setInt(3,floor->value());st->setString(4,utf8(type->currentText()));st->setInt(5,capacity->value());st->setDouble(6,fee->value());st->setString(7,utf8(status->currentText()));st->setInt(8,capacity->value());st->setUInt64(9,id.toULongLong());st->executeUpdate();},&error);if(!ok)QMessageBox::critical(this,"Could not update room",error);else{loadRooms();statusLabel_->setText("Room updated.");}
}

void StarterWindow::deleteRoom() {
 if (!requireStaffOrAdmin("delete rooms")) return;
 int r=roomsTable_->currentRow();if(r<0){QMessageBox::information(this,"Select a room","Select a room row first.");return;}QString id=roomsTable_->item(r,0)->text();if(QMessageBox::question(this,"Delete room","Delete room ID "+id+"? Rooms with linked allocation or complaint records cannot be deleted.")==QMessageBox::No)return;
 QString error;bool ok=withDb([&](sql::Connection &c){std::unique_ptr<sql::PreparedStatement> st(c.prepareStatement("DELETE FROM rooms WHERE room_id = ?"));st->setUInt64(1,static_cast<uint64_t>(id.toULongLong()));st->executeUpdate();},&error);if(!ok)QMessageBox::critical(this,"Could not delete room",error);else loadRooms();
}


void StarterWindow::loadAllocations() {
    if (!requireStaffOrAdmin("view room allocations")) return;

 if (!allocationStudent_ || !allocationRoom_ || !allocationsTable_) return;
 QString error;
 bool ok=withDb([&](sql::Connection &c){
  allocationStudent_->clear(); allocationRoom_->clear();
  std::unique_ptr<sql::PreparedStatement> students(c.prepareStatement("SELECT student_id, full_name, usn FROM active_students s WHERE NOT EXISTS (SELECT 1 FROM allocations a WHERE a.student_id=s.student_id AND a.status='ACTIVE') ORDER BY full_name"));
  std::unique_ptr<sql::ResultSet> sr(students->executeQuery());
  while(sr->next()) allocationStudent_->addItem(qstr(sr->getString("full_name"))+" ("+qstr(sr->getString("usn"))+")", QVariant::fromValue<qulonglong>(sr->getUInt64("student_id")));
  std::unique_ptr<sql::PreparedStatement> rooms(c.prepareStatement("SELECT room_id, room_number, block_name, capacity, occupied_beds FROM rooms WHERE is_active=TRUE AND status='AVAILABLE' AND occupied_beds < capacity ORDER BY block_name, room_number"));
  std::unique_ptr<sql::ResultSet> rr(rooms->executeQuery());
  while(rr->next()) allocationRoom_->addItem(qstr(rr->getString("room_number"))+" ("+qstr(rr->getString("block_name"))+") — beds left: "+QString::number(rr->getInt("capacity")-rr->getInt("occupied_beds")), QVariant::fromValue<qulonglong>(rr->getUInt64("room_id")));
  std::unique_ptr<sql::PreparedStatement> st(c.prepareStatement("SELECT a.allocation_id, a.student_id, a.room_id, s.full_name, s.usn, r.room_number, r.block_name, a.allocation_date, a.vacated_date, a.status, a.notes FROM allocations a JOIN active_students s ON s.student_id=a.student_id JOIN rooms r ON r.room_id=a.room_id ORDER BY a.allocation_id DESC"));
  std::unique_ptr<sql::ResultSet> rs(st->executeQuery()); allocationsTable_->setRowCount(0);
  while(rs->next()){int row=allocationsTable_->rowCount();allocationsTable_->insertRow(row);QString vals[]={qstr(rs->getString("allocation_id")),qstr(rs->getString("student_id")),qstr(rs->getString("room_id")),qstr(rs->getString("full_name")),qstr(rs->getString("usn")),qstr(rs->getString("room_number")),qstr(rs->getString("block_name")),qstr(rs->getString("allocation_date")),rs->isNull("vacated_date")?"":qstr(rs->getString("vacated_date")),qstr(rs->getString("status")),rs->isNull("notes")?"":qstr(rs->getString("notes"))};for(int i=0;i<11;++i)allocationsTable_->setItem(row,i,new QTableWidgetItem(vals[i]));}
 },&error);
 if(!ok && !error.isEmpty()) statusLabel_->setText("Allocations could not be loaded: "+error);
 styleStatusColumn(allocationsTable_, 9);
 filterAllocations(allocationSearch_ ? allocationSearch_->text() : QString());
}

void StarterWindow::filterAllocations(const QString &text) {
 const QString needle=text.trimmed();
 for(int row=0; row<allocationsTable_->rowCount(); ++row) {
  bool match=needle.isEmpty();
  for(int col=3; col<allocationsTable_->columnCount() && !match; ++col) {
   auto *item=allocationsTable_->item(row,col);
   if(item && item->text().contains(needle,Qt::CaseInsensitive)) match=true;
  }
  allocationsTable_->setRowHidden(row,!match);
 }
}

void StarterWindow::allocateRoom() {
 if (!requireStaffOrAdmin("allocate rooms")) return;
 if(allocationStudent_->currentIndex()<0 || allocationRoom_->currentIndex()<0){QMessageBox::information(this,"Cannot allocate","An active student and a room with available beds are required.");return;}
 const qulonglong studentId=allocationStudent_->currentData().toULongLong(); const qulonglong roomId=allocationRoom_->currentData().toULongLong();
 const QString date=allocationDate_->date().toString("yyyy-MM-dd"); const QString notes=allocationNotes_->text().trimmed(); QString error;
 bool ok=withDb([&](sql::Connection &c){
  Transaction tx(c);
  // Lock the room and student rows while checking eligibility to avoid overbooking in concurrent sessions.
  std::unique_ptr<sql::PreparedStatement> room(c.prepareStatement("SELECT capacity, occupied_beds, is_active, status FROM rooms WHERE room_id=? FOR UPDATE"));room->setUInt64(1,roomId);std::unique_ptr<sql::ResultSet> rr(room->executeQuery());
  if(!rr->next() || !rr->getBoolean("is_active") || rr->getString("status")=="MAINTENANCE" || rr->getInt("occupied_beds")>=rr->getInt("capacity")) throw std::runtime_error("This room is inactive, under maintenance, or has no available bed. Refresh and choose another room.");
  RoomOccupancy::requireUnallocatedStudent(c, studentId);
  std::unique_ptr<sql::PreparedStatement> ins(c.prepareStatement("INSERT INTO allocations (student_id, room_id, allocation_date, status, notes) VALUES (?, ?, ?, 'ACTIVE', ?)"));ins->setUInt64(1,studentId);ins->setUInt64(2,roomId);ins->setString(3,utf8(date));if(notes.isEmpty())ins->setNull(4,sql::DataType::VARCHAR);else ins->setString(4,utf8(notes));ins->executeUpdate();
  RoomOccupancy::recalculate(c, roomId);
  tx.commit();
 },&error);
 if(!ok) QMessageBox::critical(this,"Room allocation failed",error); else {allocationNotes_->clear();statusLabel_->setText("Room allocation saved.");loadRooms();loadAllocations();QMessageBox::information(this,"Allocation saved","The student has been allocated to the selected room.");}
}

void StarterWindow::vacateAllocation() {
 if (!requireStaffOrAdmin("vacate room allocations")) return;
 const int row=allocationsTable_->currentRow();if(row<0){QMessageBox::information(this,"Select allocation","Select an allocation row first.");return;}
 const QString status=allocationsTable_->item(row,9)->text();if(status!="ACTIVE"){QMessageBox::information(this,"Not active","Only active allocations can be vacated.");return;}
 const qulonglong allocationId=allocationsTable_->item(row,0)->text().toULongLong();const qulonglong roomId=allocationsTable_->item(row,2)->text().toULongLong();
 if(QMessageBox::question(this,"Vacate room","Mark this allocation as vacated and free one bed?")!=QMessageBox::Yes)return;
 QString error;bool ok=withDb([&](sql::Connection &c){Transaction tx(c);
  RoomOccupancy::vacate(c, allocationId, roomId, QDate::currentDate().toString(Qt::ISODate).toStdString());
  tx.commit();
 },&error);
 if(!ok)QMessageBox::critical(this,"Could not vacate room",error);else{statusLabel_->setText("Allocation vacated; room occupancy updated.");loadRooms();loadAllocations();}
}


void StarterWindow::loadPayments() {
    if (!requireStaffOrAdmin("view payment records")) return;

 if (!paymentStudent_ || !paymentsTable_) return;
 QString error;
 bool ok=withDb([&](sql::Connection &c){
  paymentStudent_->clear();
  std::unique_ptr<sql::PreparedStatement> ss(c.prepareStatement("SELECT student_id, full_name, usn FROM active_students ORDER BY full_name"));
  std::unique_ptr<sql::ResultSet> sr(ss->executeQuery());
  while(sr->next()) paymentStudent_->addItem(qstr(sr->getString("full_name"))+" ("+qstr(sr->getString("usn"))+")",QVariant::fromValue<qulonglong>(sr->getUInt64("student_id")));
  std::unique_ptr<sql::PreparedStatement> st(c.prepareStatement("SELECT p.payment_id,p.student_id,s.full_name,s.usn,p.amount,p.payment_date,p.payment_method,p.payment_type,p.status,p.transaction_reference,p.notes FROM payments p JOIN active_students s ON s.student_id=p.student_id ORDER BY p.payment_date DESC,p.payment_id DESC"));
  std::unique_ptr<sql::ResultSet> rs(st->executeQuery()); paymentsTable_->setRowCount(0);
  while(rs->next()){int r=paymentsTable_->rowCount();paymentsTable_->insertRow(r);QString v[]={qstr(rs->getString("payment_id")),qstr(rs->getString("student_id")),qstr(rs->getString("full_name")),qstr(rs->getString("usn")),qstr(rs->getString("amount")),qstr(rs->getString("payment_date")),qstr(rs->getString("payment_method")),qstr(rs->getString("payment_type")),qstr(rs->getString("status")),rs->isNull("transaction_reference")?"":qstr(rs->getString("transaction_reference")),rs->isNull("notes")?"":qstr(rs->getString("notes"))};for(int i=0;i<11;++i)paymentsTable_->setItem(r,i,new QTableWidgetItem(v[i]));}
 },&error);
 if(!ok && !error.isEmpty()) statusLabel_->setText("Payments unavailable (the payments table may not exist or may use a different schema): "+error);
 styleStatusColumn(paymentsTable_, 8);
 filterPayments(paymentSearch_ ? paymentSearch_->text() : QString());
}

void StarterWindow::filterPayments(const QString &text) {
 const QString needle=text.trimmed();
 for(int row=0; row<paymentsTable_->rowCount(); ++row) {
  bool match=needle.isEmpty();
  for(int col=2; col<paymentsTable_->columnCount() && !match; ++col) {
   auto *item=paymentsTable_->item(row,col);
   if(item && item->text().contains(needle,Qt::CaseInsensitive)) match=true;
  }
  paymentsTable_->setRowHidden(row,!match);
 }
}

void StarterWindow::recordPayment() {
 if (!requireStaffOrAdmin("record payments")) return;
 if(paymentStudent_->currentIndex()<0){QMessageBox::information(this,"No student","Add or activate a student before recording a payment.");return;}
 QDialog d(this);d.setWindowTitle("Record payment");QFormLayout form(&d);
 auto *amount=new QDoubleSpinBox(&d);amount->setRange(0.01,999999999.0);amount->setDecimals(2);amount->setPrefix("₹ ");
 auto *method=new QComboBox(&d);method->addItems({"CASH","UPI","CARD","BANK_TRANSFER"});
 auto *type=new QComboBox(&d);type->addItems({"HOSTEL_FEE","MESS_FEE","SECURITY_DEPOSIT","FINE","OTHER"});
 auto *status=new QComboBox(&d);status->addItems({"COMPLETED","PENDING","FAILED","REFUNDED"});
 auto *reference=lineEdit(&d,"Optional transaction reference");auto *remarks=lineEdit(&d,"Optional remarks");
 form.addRow("Student",new QLabel(paymentStudent_->currentText(),&d));form.addRow("Amount *",amount);form.addRow("Payment method",method);form.addRow("Payment type",type);form.addRow("Status",status);form.addRow("Transaction reference",reference);form.addRow("Remarks",remarks);
 auto *buttons=new QDialogButtonBox(QDialogButtonBox::Save|QDialogButtonBox::Cancel,&d);form.addRow(buttons);connect(buttons,&QDialogButtonBox::accepted,&d,&QDialog::accept);connect(buttons,&QDialogButtonBox::rejected,&d,&QDialog::reject);if(d.exec()!=QDialog::Accepted)return;
 const auto studentId=paymentStudent_->currentData().toULongLong();QString error;
 bool ok=withDb([&](sql::Connection &c){
  if(!reference->text().trimmed().isEmpty()){std::unique_ptr<sql::PreparedStatement> check(c.prepareStatement("SELECT payment_id FROM payments WHERE transaction_reference=? LIMIT 1"));check->setString(1,utf8(reference->text().trimmed()));std::unique_ptr<sql::ResultSet> rs(check->executeQuery());if(rs->next())throw std::runtime_error("That transaction reference is already recorded.");}
  std::unique_ptr<sql::PreparedStatement> st(c.prepareStatement("INSERT INTO payments (student_id,amount,payment_method,transaction_reference,payment_type,status,notes) VALUES (?,?,?,?,?,?,?)"));st->setUInt64(1,studentId);st->setDouble(2,amount->value());st->setString(3,utf8(method->currentText()));if(reference->text().trimmed().isEmpty())st->setNull(4,sql::DataType::VARCHAR);else st->setString(4,utf8(reference->text().trimmed()));st->setString(5,utf8(type->currentText()));st->setString(6,utf8(status->currentText()));if(remarks->text().trimmed().isEmpty())st->setNull(7,sql::DataType::VARCHAR);else st->setString(7,utf8(remarks->text().trimmed()));st->executeUpdate();
 },&error);
 if(!ok)QMessageBox::critical(this,"Payment not saved",error);else{statusLabel_->setText("Payment recorded.");loadPayments();QMessageBox::information(this,"Payment saved","The payment record was saved.");}
}


void StarterWindow::updateSelectedPaymentStatus() {
 if (!requireStaffOrAdmin("change payment status")) return;
    if (!paymentsTable_ || paymentsTable_->currentRow() < 0) {
        QMessageBox::information(this, "Update payment status", "Select a payment row first.");
        return;
    }
    const int row = paymentsTable_->currentRow();
    const auto *idItem = paymentsTable_->item(row, 0);
    const auto *statusItem = paymentsTable_->item(row, 8);
    if (!idItem || !statusItem) {
        QMessageBox::warning(this, "Update payment status", "The selected row is missing its payment ID or status.");
        return;
    }
    const QString paymentId = idItem->text();
    const QString oldStatus = statusItem->text().trimmed().toUpper();
    QDialog dialog(this);
    dialog.setWindowTitle("Update payment status");
    QFormLayout form(&dialog);
    auto *status = new QComboBox(&dialog);
    status->addItems({"COMPLETED", "PENDING", "FAILED", "REFUNDED"});
    const int currentIndex = status->findText(oldStatus, Qt::MatchFixedString);
    if (currentIndex >= 0) status->setCurrentIndex(currentIndex);
    form.addRow("Payment ID", new QLabel(paymentId, &dialog));
    form.addRow("New status", status);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, &dialog);
    form.addRow(buttons);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    if (dialog.exec() != QDialog::Accepted) return;
    const QString newStatus = status->currentText();
    if (newStatus == oldStatus) return;
    const auto answer = QMessageBox::question(
        this, "Confirm payment status change",
        QString("Change payment %1 status from %2 to %3?\n\n"
                "This updates the existing payment record and may affect reports.")
            .arg(paymentId, oldStatus, newStatus),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes) return;
    QString error;
    const bool ok = withDb([&](sql::Connection &c) {
        std::unique_ptr<sql::PreparedStatement> st(
            c.prepareStatement("UPDATE payments SET status=? WHERE payment_id=?"));
        st->setString(1, utf8(newStatus));
        st->setString(2, utf8(paymentId));
        if (st->executeUpdate() != 1) throw std::runtime_error("The payment record was not updated; it may have changed or been removed.");
    }, &error);
    if (!ok) {
        QMessageBox::critical(this, "Payment status not updated", error);
        return;
    }
    loadPayments();
    refreshReports();
    statusLabel_->setText(QString("Updated payment %1 status to %2.").arg(paymentId, newStatus));
}

void StarterWindow::exportSelectedPaymentReceipt() {
    if (!requireStaffOrAdmin("export payment receipts")) return;

    if (!paymentsTable_ || paymentsTable_->currentRow() < 0) {
        QMessageBox::information(this, "Payment receipt", "Select a payment row first.");
        return;
    }
    const int row = paymentsTable_->currentRow();
    auto cell = [this, row](int col) -> QString {
        const auto *item = paymentsTable_->item(row, col);
        return item ? item->text() : QString();
    };
    const QString paymentId = cell(0);
    const QString student = cell(2);
    const QString usn = cell(3);
    const QString amount = cell(4);
    const QString date = cell(5);
    const QString method = cell(6);
    const QString type = cell(7);
    const QString status = cell(8);
    const QString reference = cell(9);
    const QString remarks = cell(10);

    auto esc = [](const QString &value) { return value.toHtmlEscaped(); };
    const QString html = QString(
        "<!doctype html><html><head><meta charset=\"utf-8\"><title>Payment record %1</title><style>"
        "body{font-family:Arial,sans-serif;max-width:720px;margin:30px auto;color:#222;padding:24px}"
        "h1{font-size:22px;color:#1e40af;border-bottom:2px solid #3b82f6;padding-bottom:8px}"
        "table{border-collapse:collapse;width:100%;margin-top:16px}"
        "td,th{border:1px solid #bbb;padding:10px;text-align:left}th{background:#f1f5f9;width:35%}"
        ".note{margin-top:20px;color:#555;font-size:12px}"
        "@media print{button{display:none}body{margin:0 auto}}"
        "</style></head><body><h1>Payment Receipt</h1>"
        "<p><strong>Transaction / Receipt ID:</strong> %1</p><table>"
        "<tr><th>Student Name</th><td>%2</td></tr>"
        "<tr><th>USN / Roll No.</th><td>%3</td></tr>"
        "<tr><th>Amount Paid</th><td><strong>₹%4</strong></td></tr>"
        "<tr><th>Payment Date</th><td>%5</td></tr>"
        "<tr><th>Payment Method</th><td>%6</td></tr>"
        "<tr><th>Fee Type</th><td>%7</td></tr>"
        "<tr><th>Status</th><td>%8</td></tr>"
        "<tr><th>Transaction Reference</th><td>%9</td></tr>"
        "<tr><th>Remarks</th><td>%10</td></tr>"
        "</table><p class=\"note\">This document reproduces the official payment transaction recorded in HOSTEL ACCOMADATION MANAGEMENT SYSTEM. Generated on %11.</p>"
        "<p style=\"text-align:center;margin-top:16px\"><button onclick=\"window.print()\">Print Document</button></p></body></html>")
        .arg(esc(paymentId), esc(student), esc(usn), esc(amount), esc(date),
             esc(method), esc(type), esc(status), esc(reference), esc(remarks),
             QDateTime::currentDateTime().toString("dd-MM-yyyy HH:mm"));

    saveDocument(this, "Save Payment Receipt", QString("Payment-Receipt-%1").arg(paymentId), html);
}

void StarterWindow::loadComplaints() {
    if (!requireStaffOrAdmin("view complaints")) return;

 if(!complaintsTable_) return; QString error;
 bool ok=withDb([&](sql::Connection &c){
  std::unique_ptr<sql::PreparedStatement> st(c.prepareStatement("SELECT c.complaint_id,s.full_name,s.usn,COALESCE(CONCAT(r.block_name,'-',r.room_number),''),c.category,c.description,c.priority,c.status,c.complaint_date,COALESCE(c.resolution_comment,'') FROM complaints c JOIN active_students s ON s.student_id=c.student_id LEFT JOIN rooms r ON r.room_id=c.room_id ORDER BY c.complaint_date DESC,c.complaint_id DESC"));
  std::unique_ptr<sql::ResultSet> rs(st->executeQuery()); complaintsTable_->setRowCount(0); while(rs->next()){int r=complaintsTable_->rowCount();complaintsTable_->insertRow(r);for(int i=0;i<10;++i)complaintsTable_->setItem(r,i,new QTableWidgetItem(qstr(rs->getString(i+1))));}
 },&error); if(!ok&&!error.isEmpty())statusLabel_->setText("Complaints unavailable (check that the complaints table exists): "+error); styleStatusColumn(complaintsTable_, 7); filterComplaints(complaintSearch_ ? complaintSearch_->text() : QString());
}
void StarterWindow::filterComplaints(const QString &text) {
 if(!complaintsTable_) return; const QString needle=text.trimmed(); for(int row=0;row<complaintsTable_->rowCount();++row){bool match=needle.isEmpty(); for(int col=1;!match&&col<complaintsTable_->columnCount();++col){auto *cell=complaintsTable_->item(row,col); if(cell&&cell->text().contains(needle,Qt::CaseInsensitive)) match=true;} complaintsTable_->setRowHidden(row,!match); }
}
void StarterWindow::addComplaint() {
 if (!requireAdmin("submit complaints")) return;
 QDialog d(this); d.setWindowTitle("Submit complaint"); QFormLayout form(&d); QComboBox studentWidget(&d); auto *student=&studentWidget; QComboBox roomWidget(&d); auto *room=&roomWidget; auto *category=new QComboBox(&d); category->addItems({"ELECTRICAL","PLUMBING","CLEANING","FURNITURE","INTERNET","OTHER"}); auto *priority=new QComboBox(&d); priority->addItems({"LOW","MEDIUM","HIGH","URGENT"}); auto *description=new QLineEdit(&d); description->setMinimumWidth(360);
 QString error; bool loaded=withDb([&](sql::Connection &c){std::unique_ptr<sql::PreparedStatement> st(c.prepareStatement("SELECT student_id,full_name,usn FROM active_students WHERE status='ACTIVE' ORDER BY full_name"));std::unique_ptr<sql::ResultSet> rs(st->executeQuery());while(rs->next())student->addItem(qstr(rs->getString("full_name"))+" ("+qstr(rs->getString("usn"))+")",QVariant::fromValue<qulonglong>(rs->getUInt64("student_id")));std::unique_ptr<sql::PreparedStatement> rt(c.prepareStatement("SELECT room_id,room_number,block_name FROM rooms ORDER BY block_name,room_number"));std::unique_ptr<sql::ResultSet> rr(rt->executeQuery());room->addItem("No room selected",QVariant());while(rr->next())room->addItem(qstr(rr->getString("block_name"))+" - "+qstr(rr->getString("room_number")),QVariant::fromValue<qulonglong>(rr->getUInt64("room_id")));},&error);
 if(!loaded){QMessageBox::critical(this,"Could not load form",error);return;} form.addRow("Student",student);form.addRow("Room",room);form.addRow("Category",category);form.addRow("Priority",priority);form.addRow("Description *",description); auto *buttons=new QDialogButtonBox(QDialogButtonBox::Save|QDialogButtonBox::Cancel,&d);form.addRow(buttons);connect(buttons,&QDialogButtonBox::accepted,&d,&QDialog::accept);connect(buttons,&QDialogButtonBox::rejected,&d,&QDialog::reject);if(d.exec()!=QDialog::Accepted)return;
 if(student->currentIndex()<0||description->text().trimmed().isEmpty()){QMessageBox::warning(this,"Required information","Choose a student and enter a description.");return;} error.clear(); bool ok=withDb([&](sql::Connection &c){std::unique_ptr<sql::PreparedStatement> st(c.prepareStatement("INSERT INTO complaints(student_id,room_id,category,description,priority,status) VALUES(?,?,?,?,?,'SUBMITTED')"));st->setUInt64(1,student->currentData().toULongLong());if(room->currentIndex()==0)st->setNull(2,sql::DataType::BIGINT);else st->setUInt64(2,room->currentData().toULongLong());st->setString(3,utf8(category->currentText()));st->setString(4,utf8(description->text().trimmed()));st->setString(5,utf8(priority->currentText()));st->executeUpdate();},&error);if(!ok)QMessageBox::critical(this,"Complaint not saved",error);else{loadComplaints();statusLabel_->setText("Complaint submitted.");}
}
void StarterWindow::updateComplaintStatus(){
 if (!requireStaffOrAdmin("change complaint status")) return;int r=complaintsTable_->currentRow();if(r<0){QMessageBox::information(this,"Select complaint","Select a complaint row first.");return;}QDialog d(this);d.setWindowTitle("Update complaint");QFormLayout form(&d);auto *status=new QComboBox(&d);status->addItems({"SUBMITTED","IN_PROGRESS","RESOLVED","REJECTED"});int i=status->findText(complaintsTable_->item(r,7)->text());if(i>=0)status->setCurrentIndex(i);auto *comment=lineEdit(&d,"Resolution / update note");form.addRow("Status",status);form.addRow("Comment",comment);auto *buttons=new QDialogButtonBox(QDialogButtonBox::Save|QDialogButtonBox::Cancel,&d);form.addRow(buttons);connect(buttons,&QDialogButtonBox::accepted,&d,&QDialog::accept);connect(buttons,&QDialogButtonBox::rejected,&d,&QDialog::reject);if(d.exec()!=QDialog::Accepted)return;QString id=complaintsTable_->item(r,0)->text(),error;bool ok=withDb([&](sql::Connection &c){std::unique_ptr<sql::PreparedStatement> st(c.prepareStatement("UPDATE complaints SET status=?,resolution_comment=?,resolved_at=CASE WHEN ?='RESOLVED' THEN CURRENT_TIMESTAMP ELSE NULL END WHERE complaint_id=?"));st->setString(1,utf8(status->currentText()));if(comment->text().trimmed().isEmpty())st->setNull(2,sql::DataType::VARCHAR);else st->setString(2,utf8(comment->text().trimmed()));st->setString(3,utf8(status->currentText()));st->setUInt64(4,id.toULongLong());st->executeUpdate();},&error);if(!ok)QMessageBox::critical(this,"Update failed",error);else loadComplaints();}

void StarterWindow::loadVisitors(){
    if (!requireStaffOrAdmin("view visitor records")) return;
if(!visitorsTable_)return;QString error;bool ok=withDb([&](sql::Connection &c){std::unique_ptr<sql::PreparedStatement> st(c.prepareStatement("SELECT e.visitor_entry_id,v.visitor_id,v.visitor_name,v.phone,s.full_name,s.usn,e.relationship_to_student,e.purpose,e.entry_time,COALESCE(e.exit_time,''),e.status FROM visitor_entries e JOIN visitors v ON v.visitor_id=e.visitor_id JOIN active_students s ON s.student_id=e.student_id ORDER BY e.entry_time DESC,e.visitor_entry_id DESC"));std::unique_ptr<sql::ResultSet> rs(st->executeQuery());visitorsTable_->setRowCount(0);while(rs->next()){int r=visitorsTable_->rowCount();visitorsTable_->insertRow(r);for(int i=0;i<11;++i)visitorsTable_->setItem(r,i,new QTableWidgetItem(qstr(rs->getString(i+1))));}},&error);if(!ok&&!error.isEmpty())statusLabel_->setText("Visitor log unavailable (check visitors and visitor_entries tables): "+error); styleStatusColumn(visitorsTable_, 10); filterVisitors(visitorSearch_ ? visitorSearch_->text() : QString());}
void StarterWindow::filterVisitors(const QString &text) { if(!visitorsTable_) return; const QString needle=text.trimmed(); for(int row=0;row<visitorsTable_->rowCount();++row){bool match=needle.isEmpty(); for(int col=2;!match&&col<visitorsTable_->columnCount();++col){auto *cell=visitorsTable_->item(row,col); if(cell&&cell->text().contains(needle,Qt::CaseInsensitive)) match=true;} visitorsTable_->setRowHidden(row,!match); } }
void StarterWindow::registerVisitor(){
 if (!requireStaffOrAdmin("register visitors")) return;QDialog d(this); d.setWindowTitle("Register / check in visitor"); QFormLayout form(&d); form.setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow); if (QScreen *screen = d.screen()) { const int width = qMax(280, qMin(520, screen->availableGeometry().width() - 32)); d.setMinimumWidth(qMin(420, width)); d.setMaximumWidth(width); }auto *name=lineEdit(&d,"Visitor full name");auto *phone=lineEdit(&d,"Phone number");auto *email=lineEdit(&d,"Email (optional)");QComboBox studentWidget(&d);auto *student=&studentWidget;auto *relationship=lineEdit(&d,"e.g. Parent, sibling");auto *purpose=lineEdit(&d,"Purpose of visit");auto *notes=lineEdit(&d,"Optional notes");QString error;bool loaded=withDb([&](sql::Connection &c){std::unique_ptr<sql::PreparedStatement> st(c.prepareStatement("SELECT student_id,full_name,usn FROM active_students WHERE status='ACTIVE' ORDER BY full_name"));std::unique_ptr<sql::ResultSet> rs(st->executeQuery());while(rs->next())student->addItem(qstr(rs->getString("full_name"))+" ("+qstr(rs->getString("usn"))+")",QVariant::fromValue<qulonglong>(rs->getUInt64("student_id")));},&error);if(!loaded){QMessageBox::critical(this,"Could not load students",error);return;}form.addRow("Visitor name *",name);form.addRow("Phone *",phone);form.addRow("Email",email);form.addRow("Visiting student",student);form.addRow("Relationship *",relationship);form.addRow("Purpose *",purpose);form.addRow("Notes",notes);auto *buttons=new QDialogButtonBox(QDialogButtonBox::Save|QDialogButtonBox::Cancel,&d);form.addRow(buttons);connect(buttons, &QDialogButtonBox::accepted, &d, [&] {
     QString message = PersonValidation::contact(name->text(), phone->text(), email->text());
     if (message.isEmpty() && (relationship->text().trimmed().isEmpty() || purpose->text().trimmed().isEmpty() || student->currentIndex()<0))
         message = "Please select a student and enter the relationship and purpose of the visit.";
     if (message.isEmpty()) d.accept();
     else QMessageBox::warning(&d, "Invalid information", message);
 });connect(buttons,&QDialogButtonBox::rejected,&d,&QDialog::reject);if(d.exec()!=QDialog::Accepted)return;if(name->text().trimmed().isEmpty()||phone->text().trimmed().isEmpty()||relationship->text().trimmed().isEmpty()||purpose->text().trimmed().isEmpty()||student->currentIndex()<0){QMessageBox::warning(this,"Required information","Fill all required fields and choose a student.");return;}error.clear();bool ok=withDb([&](sql::Connection &c){std::unique_ptr<sql::PreparedStatement> find(c.prepareStatement("SELECT visitor_id FROM visitors WHERE phone=? ORDER BY visitor_id LIMIT 1"));find->setString(1,utf8(phone->text().trimmed()));std::unique_ptr<sql::ResultSet> rs(find->executeQuery());uint64_t visitorId=0;if(rs->next())visitorId=rs->getUInt64("visitor_id");else{std::unique_ptr<sql::PreparedStatement> ins(c.prepareStatement("INSERT INTO visitors(visitor_name,phone,email) VALUES(?,?,?)"));ins->setString(1,utf8(name->text().trimmed()));ins->setString(2,utf8(phone->text().trimmed()));if(email->text().trimmed().isEmpty())ins->setNull(3,sql::DataType::VARCHAR);else ins->setString(3,utf8(email->text().trimmed()));ins->executeUpdate();std::unique_ptr<sql::Statement> q(c.createStatement());std::unique_ptr<sql::ResultSet> id(q->executeQuery("SELECT LAST_INSERT_ID() AS id"));id->next();visitorId=id->getUInt64("id");}
        bool hasVisitDate = false;
        bool visitDateGenerated = false;
        std::unique_ptr<sql::PreparedStatement> dateColumn(c.prepareStatement(
            "SELECT GENERATION_EXPRESSION FROM INFORMATION_SCHEMA.COLUMNS WHERE TABLE_SCHEMA = DATABASE() "
            "AND TABLE_NAME = 'visitor_entries' AND COLUMN_NAME = 'visit_date'"));
        std::unique_ptr<sql::ResultSet> dateColumnRow(dateColumn->executeQuery());
        if (dateColumnRow->next()) {
            hasVisitDate = true;
            visitDateGenerated = !qstr(dateColumnRow->getString("GENERATION_EXPRESSION")).trimmed().isEmpty();
        }
        dateColumnRow.reset();
        dateColumn.reset();
        const QString entrySql = hasVisitDate && !visitDateGenerated
            ? "INSERT INTO visitor_entries(visitor_id,student_id,relationship_to_student,purpose,visit_date,entry_time,status,notes) VALUES(?,?,?,?, CURRENT_DATE, CURRENT_TIMESTAMP, 'INSIDE', ?)"
            : "INSERT INTO visitor_entries(visitor_id,student_id,relationship_to_student,purpose,entry_time,status,notes) VALUES(?,?,?,?, CURRENT_TIMESTAMP, 'INSIDE', ?)";
        std::unique_ptr<sql::PreparedStatement> entry(c.prepareStatement(utf8(entrySql)));entry->setUInt64(1,visitorId);entry->setUInt64(2,student->currentData().toULongLong());entry->setString(3,utf8(relationship->text().trimmed()));entry->setString(4,utf8(purpose->text().trimmed()));if(notes->text().trimmed().isEmpty())entry->setNull(5,sql::DataType::VARCHAR);else entry->setString(5,utf8(notes->text().trimmed()));entry->executeUpdate();},&error);if(!ok)QMessageBox::critical(this,"Visitor not checked in",error);else{loadVisitors();statusLabel_->setText("Visitor checked in.");}}
void StarterWindow::checkOutVisitor(){
 if (!requireStaffOrAdmin("check visitors out")) return;int r=visitorsTable_->currentRow();if(r<0){QMessageBox::information(this,"Select visit","Select a visitor row first.");return;}if(visitorsTable_->item(r,10)->text()=="EXITED"){QMessageBox::information(this,"Already checked out","This visit is already marked exited.");return;}QString id=visitorsTable_->item(r,0)->text(),error;bool ok=withDb([&](sql::Connection &c){std::unique_ptr<sql::PreparedStatement> st(c.prepareStatement("UPDATE visitor_entries SET status='EXITED',exit_time=CURRENT_TIMESTAMP WHERE visitor_entry_id=? AND status='INSIDE'"));st->setUInt64(1,id.toULongLong());st->executeUpdate();},&error);if(!ok)QMessageBox::critical(this,"Check-out failed",error);else loadVisitors();}

void StarterWindow::loadLeaveRequests(){
    if (!requireStaffOrAdmin("view leave requests")) return;
if(!leaveTable_)return;QString error;bool ok=withDb([&](sql::Connection &c){std::unique_ptr<sql::PreparedStatement> st(c.prepareStatement("SELECT l.leave_id,l.student_id,s.full_name,s.usn,l.from_date,l.to_date,l.reason,l.applied_at,l.status,COALESCE(l.approval_comment,'') FROM leave_requests l JOIN active_students s ON s.student_id=l.student_id ORDER BY l.applied_at DESC,l.leave_id DESC"));std::unique_ptr<sql::ResultSet> rs(st->executeQuery());leaveTable_->setRowCount(0);while(rs->next()){int r=leaveTable_->rowCount();leaveTable_->insertRow(r);for(int i=0;i<10;++i)leaveTable_->setItem(r,i,new QTableWidgetItem(qstr(rs->getString(i+1))));}},&error);if(!ok&&!error.isEmpty())statusLabel_->setText("Leave requests unavailable (check leave_requests table): "+error); styleStatusColumn(leaveTable_, 8); filterLeaveRequests(leaveSearch_ ? leaveSearch_->text() : QString());}
void StarterWindow::filterLeaveRequests(const QString &text){if(!leaveTable_)return;const QString needle=text.trimmed();for(int row=0;row<leaveTable_->rowCount();++row){bool match=needle.isEmpty();for(int col=2;!match&&col<leaveTable_->columnCount();++col){auto *cell=leaveTable_->item(row,col);if(cell&&cell->text().contains(needle,Qt::CaseInsensitive))match=true;}leaveTable_->setRowHidden(row,!match);}}
void StarterWindow::applyLeaveRequest(){
 if (!requireAdmin("submit leave requests")) return;QDialog d(this);d.setWindowTitle("Apply for leave");QFormLayout form(&d);QComboBox studentWidget(&d);auto *student=&studentWidget;auto *from=new QDateEdit(QDate::currentDate(),&d);from->setCalendarPopup(true);auto *to=new QDateEdit(QDate::currentDate().addDays(1),&d);to->setCalendarPopup(true);auto *reason=new QLineEdit(&d);reason->setMinimumWidth(340);QString error;bool loaded=withDb([&](sql::Connection &c){std::unique_ptr<sql::PreparedStatement> st(c.prepareStatement("SELECT student_id,full_name,usn FROM active_students WHERE status='ACTIVE' ORDER BY full_name"));std::unique_ptr<sql::ResultSet> rs(st->executeQuery());while(rs->next())student->addItem(qstr(rs->getString("full_name"))+" ("+qstr(rs->getString("usn"))+")",QVariant::fromValue<qulonglong>(rs->getUInt64("student_id")));},&error);if(!loaded){QMessageBox::critical(this,"Could not load students",error);return;}form.addRow("Student",student);form.addRow("From",from);form.addRow("To",to);form.addRow("Reason *",reason);auto *buttons=new QDialogButtonBox(QDialogButtonBox::Save|QDialogButtonBox::Cancel,&d);form.addRow(buttons);connect(buttons,&QDialogButtonBox::accepted,&d,&QDialog::accept);connect(buttons,&QDialogButtonBox::rejected,&d,&QDialog::reject);if(d.exec()!=QDialog::Accepted)return;if(student->currentIndex()<0||reason->text().trimmed().isEmpty()||to->date()<from->date()){QMessageBox::warning(this,"Invalid request","Choose a student, enter a reason, and ensure the end date is not before the start date.");return;}error.clear();bool ok=withDb([&](sql::Connection &c){std::unique_ptr<sql::PreparedStatement> st(c.prepareStatement("INSERT INTO leave_requests(student_id,from_date,to_date,reason,status) VALUES(?,?,?,?,'PENDING')"));st->setUInt64(1,student->currentData().toULongLong());st->setString(2,utf8(from->date().toString("yyyy-MM-dd")));st->setString(3,utf8(to->date().toString("yyyy-MM-dd")));st->setString(4,utf8(reason->text().trimmed()));st->executeUpdate();},&error);if(!ok)QMessageBox::critical(this,"Leave request not saved",error);else { loadLeaveRequests(); updateAlertBadge(); }}
void StarterWindow::reviewLeaveRequest(){
 if (!requireStaffOrAdmin("review leave requests")) return;int r=leaveTable_->currentRow();if(r<0){QMessageBox::information(this,"Select request","Select a leave request first.");return;}if(leaveTable_->item(r,8)->text()!="PENDING"){QMessageBox::information(this,"Already reviewed","Only pending requests can be reviewed.");return;}QDialog d(this);d.setWindowTitle("Review leave request");QFormLayout form(&d);auto *status=new QComboBox(&d);status->addItems({"APPROVED","REJECTED"});auto *comment=lineEdit(&d,"Optional approval / rejection comment");form.addRow("Decision",status);form.addRow("Comment",comment);auto *buttons=new QDialogButtonBox(QDialogButtonBox::Save|QDialogButtonBox::Cancel,&d);form.addRow(buttons);connect(buttons,&QDialogButtonBox::accepted,&d,&QDialog::accept);connect(buttons,&QDialogButtonBox::rejected,&d,&QDialog::reject);if(d.exec()!=QDialog::Accepted)return;QString id=leaveTable_->item(r,0)->text(),error;bool ok=withDb([&](sql::Connection &c){std::unique_ptr<sql::PreparedStatement> st(c.prepareStatement("UPDATE leave_requests SET status=?,approval_comment=?,reviewed_at=CURRENT_TIMESTAMP WHERE leave_id=? AND status='PENDING'"));st->setString(1,utf8(status->currentText()));if(comment->text().trimmed().isEmpty())st->setNull(2,sql::DataType::VARCHAR);else st->setString(2,utf8(comment->text().trimmed()));st->setUInt64(3,id.toULongLong());st->executeUpdate();},&error);if(!ok)QMessageBox::critical(this,"Review failed",error);else { loadLeaveRequests(); updateAlertBadge(); }}


void StarterWindow::refreshReports() {
    if (!requireStaffOrAdmin("view reports")) return;

 if (!reportsTable_) return;
 reportsTable_->setRowCount(0);
 auto addMetric=[this](const QString &metric,const QString &value,const QString &details={}) {
  const int row=reportsTable_->rowCount(); reportsTable_->insertRow(row);
  reportsTable_->setItem(row,0,new QTableWidgetItem(metric));
  reportsTable_->setItem(row,1,new QTableWidgetItem(value));
  reportsTable_->setItem(row,2,new QTableWidgetItem(details));
 };
 QString error;
 const bool ok=withDb([&](sql::Connection &c) {
  { std::unique_ptr<sql::Statement> st(c.createStatement()); std::unique_ptr<sql::ResultSet> rs(st->executeQuery("SELECT COUNT(*) AS total, SUM(status='ACTIVE') AS active FROM active_students"));
    if(rs->next()) addMetric("Students",qstr(rs->getString("total")),QString("Active: %1").arg(rs->isNull("active")?"0":qstr(rs->getString("active")))); }
  { std::unique_ptr<sql::Statement> st(c.createStatement()); std::unique_ptr<sql::ResultSet> rs(st->executeQuery("SELECT COUNT(*) AS total, COALESCE(SUM(capacity),0) AS capacity, COALESCE(SUM(occupied_beds),0) AS occupied FROM rooms WHERE is_active=TRUE"));
    if(rs->next()) { const auto cap=rs->getUInt64("capacity"), occ=rs->getUInt64("occupied"); addMetric("Active rooms",qstr(rs->getString("total")),QString("Beds occupied: %1 / %2").arg(occ).arg(cap)); addMetric("Bed occupancy",cap?QString::number(100.0*double(occ)/double(cap),'f',1)+"%":"0%","Based on occupied_beds / capacity"); } }
  // Optional modules are isolated so one missing table/column does not stop
  // the rest of the report from loading. This is important for databases that
  // have not enabled every optional module yet.
  try {
    std::unique_ptr<sql::Statement> st(c.createStatement());
    std::unique_ptr<sql::ResultSet> rs(st->executeQuery("SELECT (SELECT COUNT(*) FROM payments) AS total, (SELECT COALESCE(SUM(amount),0) FROM payments WHERE UPPER(status) IN ('PAID','COMPLETED')) AS paid, (SELECT COALESCE(SUM(GREATEST(fc.amount-COALESCE(pa.applied,0),0)),0) FROM fee_charges fc LEFT JOIN (SELECT a.charge_id,SUM(a.amount_applied) AS applied FROM payment_allocations a JOIN payments p ON p.payment_id=a.payment_id AND UPPER(p.status) IN ('PAID','COMPLETED') GROUP BY a.charge_id) pa ON pa.charge_id=fc.charge_id WHERE fc.status='OPEN') AS pending"));
    if(rs->next()) { addMetric("Payment records",qstr(rs->getString("total")),"Payment records found"); addMetric("Payments completed/paid",qstr(rs->getString("paid")),"Collected amount in database currency"); addMetric("Outstanding fee balance",qstr(rs->getString("pending")),"Open charges less completed payment allocations"); }
  } catch (const std::exception &e) { (void)e; addMetric("Payments", "Unavailable", QStringLiteral("Data unavailable")); }
  try {
    std::unique_ptr<sql::Statement> st(c.createStatement());
    std::unique_ptr<sql::ResultSet> rs(st->executeQuery("SELECT COUNT(*) AS total, SUM(status='PENDING') AS pending FROM leave_requests"));
    if(rs->next()) addMetric("Leave requests",qstr(rs->getString("total")),QString("Pending: %1").arg(rs->isNull("pending")?"0":qstr(rs->getString("pending"))));
  } catch (const std::exception &e) { (void)e; addMetric("Leave requests", "Unavailable", QStringLiteral("Data unavailable")); }
  try {
    std::unique_ptr<sql::Statement> st(c.createStatement());
    std::unique_ptr<sql::ResultSet> rs(st->executeQuery("SELECT COUNT(*) AS total, SUM(status='SUBMITTED') AS open_count FROM complaints"));
    if(rs->next()) addMetric("Complaints",qstr(rs->getString("total")),QString("Submitted: %1").arg(rs->isNull("open_count")?"0":qstr(rs->getString("open_count"))));
  } catch (const std::exception &e) { (void)e; addMetric("Complaints", "Unavailable", QStringLiteral("Data unavailable")); }
  try {
    std::unique_ptr<sql::Statement> st(c.createStatement());
    std::unique_ptr<sql::ResultSet> rs(st->executeQuery("SELECT COUNT(*) AS total, SUM(status='INSIDE') AS inside_count FROM visitor_entries"));
    if(rs->next()) addMetric("Visitor entries",qstr(rs->getString("total")),QString("Currently inside: %1").arg(rs->isNull("inside_count")?"0":qstr(rs->getString("inside_count"))));
  } catch (const std::exception &e) { (void)e; addMetric("Visitor entries", "Unavailable", QStringLiteral("Data unavailable")); }
 },&error);
 if (!ok) {
  addMetric("Report status", "Some metrics unavailable", error);
  // Do not put a long report error in the top connection badge: it wraps
  // vertically and expands the header before the first manual refresh.
  statusLabel_->setToolTip("Database connection status. Report details: " + error);
 } else {
  statusLabel_->setToolTip("MySQL connection is available. Reports refreshed from the database.");
 }
}

void StarterWindow::exportReportCsv() {
    if (!requireStaffOrAdmin("export reports")) return;

 if (!reportsTable_ || reportsTable_->rowCount()==0) { QMessageBox::information(this,"No report data","Refresh reports before exporting."); return; }
 const QString path=QFileDialog::getSaveFileName(this,"Export report","hostel_report.csv","CSV files (*.csv)");
 if(path.isEmpty()) return;
 QFile file(path); if(!file.open(QIODevice::WriteOnly|QIODevice::Text)) { QMessageBox::critical(this,"Export failed",file.errorString()); return; }
 QTextStream out(&file);
 out << QChar(0xFEFF); // UTF-8 BOM for spreadsheet compatibility
 out << "Metric,Value,Details\n";
 for(int row=0;row<reportsTable_->rowCount();++row) {
  QStringList cells; for(int col=0;col<reportsTable_->columnCount();++col) cells << csvCell(reportsTable_->item(row,col)?reportsTable_->item(row,col)->text():QString());
  out << cells.join(',') << "\n";
 }
 file.close(); QMessageBox::information(this,"Report exported","CSV report saved successfully.");
}

// ============================================================
// GATE PASS — printable HTML document for selected student
// ============================================================
void StarterWindow::exportStudentGatePass() {
    if (!requireStaffOrAdmin("export student gate passes")) return;

    if (!studentsTable_ || studentsTable_->currentRow() < 0) {
        QMessageBox::information(this, "Gate Pass", "Select a student row first.");
        return;
    }
    const int row = studentsTable_->currentRow();
    auto cell = [this, row](int col) -> QString {
        const auto *item = studentsTable_->item(row, col);
        return item ? item->text() : QString();
    };
    const QString studentId = cell(0);
    const QString name     = cell(1);
    const QString usn      = cell(2);
    const QString phone    = cell(3);
    const QString dept     = cell(4);
    const QString semester = cell(5);
    const QString status   = cell(6);

    QString guardian, address, dob, roomInfo, error;
    if (!withDb([&](sql::Connection &c) {
        std::unique_ptr<sql::PreparedStatement> st(c.prepareStatement(
            "SELECT s.guardian_name, s.guardian_phone, s.address, s.date_of_birth, "
            "CASE WHEN r.room_id IS NULL THEN NULL ELSE CONCAT(r.block_name,' - Room ',r.room_number) END AS room "
            "FROM active_students s LEFT JOIN allocations a ON a.student_id=s.student_id AND a.status='ACTIVE' "
            "LEFT JOIN rooms r ON r.room_id=a.room_id WHERE s.student_id=?"));
        st->setUInt64(1, studentId.toULongLong());
        std::unique_ptr<sql::ResultSet> rs(st->executeQuery());
        if (!rs->next()) throw std::runtime_error("Refresh the student list and select an active student.");
        if (!rs->isNull("guardian_name")) guardian = qstr(rs->getString("guardian_name"));
        if (!rs->isNull("guardian_phone")) {
            const QString number = qstr(rs->getString("guardian_phone"));
            if (!number.isEmpty()) guardian += " (" + number + ")";
        }
        if (!rs->isNull("address")) address = qstr(rs->getString("address"));
        if (!rs->isNull("date_of_birth")) dob = qstr(rs->getString("date_of_birth"));
        roomInfo = rs->isNull("room") ? QStringLiteral("Not allocated") : qstr(rs->getString("room"));
        if (rs->next()) throw std::runtime_error("Multiple active rooms found. Vacate the incorrect allocation before issuing the pass.");
    }, &error)) {
        QMessageBox::warning(this, "Gate Pass", error);
        return;
    }

    QString html;
    QTextStream out(&html);
    out << "<html><body style='font-family:sans-serif;font-size:11pt;color:#172033'>"
        << "<p align='center'><b>HOSTEL ACCOMADATION MANAGEMENT SYSTEM</b></p>"
        << "<h2 align='center'>Student Gate Pass</h2>";
    const QImage photo(QString("avatars/student_%1.png").arg(studentId));
    if (!photo.isNull()) {
        const QImage thumb = photo.scaled(112, 132, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        QBuffer buffer;
        if (buffer.open(QIODevice::WriteOnly) && thumb.save(&buffer, "PNG"))
            out << "<p align='center'><img width='" << thumb.width() << "' height='" << thumb.height()
                << "' src='data:image/png;base64," << buffer.data().toBase64() << "'></p>";
    }
    out << "<table width='100%' cellspacing='0' cellpadding='5'>";
    auto field = [&](const QString &label, const QString &value) {
        out << "<tr><td width='36%' bgcolor='#edf2f7'><b>" << label.toHtmlEscaped()
            << "</b></td><td>" << (value.isEmpty() ? QStringLiteral("—") : value.toHtmlEscaped()) << "</td></tr>";
    };
    field("Full name", name);
    field("USN / Roll no.", usn);
    field("Department", dept);
    field("Semester", semester);
    field("Phone", phone);
    field("Date of birth", dob);
    field("Room assigned", roomInfo);
    field("Status", status);
    field("Guardian / Emergency contact", guardian);
    field("Address", address);
    field("Issue date", QDate::currentDate().toString("dd-MM-yyyy"));
    out << "</table><p>This gate pass is subject to warden verification.</p><br>"
        << "<table width='100%'><tr><td>____________________<br>Student signature</td>"
        << "<td align='right'>____________________<br>Warden / Authority</td></tr></table></body></html>";

    saveDocument(this, "Save Gate Pass", QString("GatePass-%1").arg(usn), html);
}

// ============================================================
// NO-DUES CLEARANCE CERTIFICATE
// ============================================================
void StarterWindow::exportStudentNoDuesCertificate() {
    if (!requireStaffOrAdmin("export no-dues certificates")) return;

    if (!studentsTable_ || studentsTable_->currentRow() < 0) {
        QMessageBox::information(this, "No-Dues Certificate", "Select a student row first.");
        return;
    }
    const int row = studentsTable_->currentRow();
    auto cell = [this, row](int col) -> QString {
        const auto *item = studentsTable_->item(row, col);
        return item ? item->text() : QString();
    };
    const QString studentId = cell(0);
    const QString name = cell(1);
    const QString usn  = cell(2);
    const QString dept = cell(4);
    const QString sem  = cell(5);

    double totalDues = 0;
    QString roomInfo, guardian, guardianPhone;
    withDb([&](sql::Connection &c) {
        try {
            std::unique_ptr<sql::PreparedStatement> st(c.prepareStatement(
                "SELECT COALESCE(SUM(GREATEST(fc.amount-COALESCE(pa.applied,0),0)),0) AS dues "
                "FROM fee_charges fc LEFT JOIN (SELECT a.charge_id,SUM(a.amount_applied) AS applied "
                "FROM payment_allocations a JOIN payments p ON p.payment_id=a.payment_id "
                "WHERE p.student_id=? AND UPPER(p.status) IN ('COMPLETED','PAID') GROUP BY a.charge_id) pa "
                "ON pa.charge_id=fc.charge_id WHERE fc.student_id=? AND fc.status='OPEN'"));
            st->setUInt64(1, studentId.toULongLong());
            st->setUInt64(2, studentId.toULongLong());
            std::unique_ptr<sql::ResultSet> rs(st->executeQuery());
            if (rs->next()) totalDues = rs->getDouble("dues");
        } catch (...) {}
        try {
            std::unique_ptr<sql::PreparedStatement> st(c.prepareStatement(
                "SELECT guardian_name, guardian_phone FROM active_students WHERE student_id=?"));
            st->setUInt64(1, studentId.toULongLong());
            std::unique_ptr<sql::ResultSet> rs(st->executeQuery());
            if (rs->next()) { guardian = qstr(rs->getString("guardian_name")); guardianPhone = qstr(rs->getString("guardian_phone")); }
        } catch (...) {}
        try {
            std::unique_ptr<sql::PreparedStatement> st(c.prepareStatement(
                "SELECT CONCAT(r.block_name,' - Room ',r.room_number) AS room FROM allocations a JOIN rooms r ON r.room_id=a.room_id WHERE a.student_id=? AND a.status='ACTIVE' LIMIT 1"));
            st->setUInt64(1, studentId.toULongLong());
            std::unique_ptr<sql::ResultSet> rs(st->executeQuery());
            if (rs->next()) roomInfo = qstr(rs->getString("room"));
        } catch (...) {}
    }, nullptr);

    auto esc = [](const QString &v) { return v.toHtmlEscaped(); };
    const QString today = QDate::currentDate().toString("dd MMMM yyyy");
    const QString duesText = (totalDues <= 0.0) ? "NIL" : QString("Rs. %1 (Outstanding)").arg(totalDues, 0, 'f', 2);
    const bool cleared = (totalDues <= 0.0);

    QString html;
    QTextStream out(&html);
    out << "<!doctype html><html><head><meta charset=\"utf-8\"><title>No-Dues Clearance Certificate</title>\n"
           "<style>*{box-sizing:border-box;margin:0;padding:0}body{font-family:Arial,sans-serif;background:#f8fafc;display:flex;justify-content:center;padding:36px}\n"
           ".card{background:#fff;border:2px solid #0d6efd;border-radius:12px;width:720px;overflow:hidden}\n"
           ".header{background:#0f172a;color:#fff;padding:24px;text-align:center}.header h1{font-size:20px;font-weight:700}.header p{font-size:12px;opacity:.75;margin-top:4px}\n"
           ".cert-title{background:#1e40af;color:#fff;text-align:center;padding:12px;font-size:15px;font-weight:700;letter-spacing:2px}\n"
           ".body{padding:28px 36px}table{width:100%;border-collapse:collapse;margin:16px 0}\n"
           "td{padding:9px 12px;border:1px solid #e2e8f0;font-size:13px}td:first-child{background:#f1f5f9;font-weight:700;color:#475569;width:38%}\n"
           ".cleared{color:#15803d;font-weight:700;background:#dcfce7;display:inline-block;padding:2px 10px;border-radius:10px}\n"
           ".outstanding{color:#b91c1c;font-weight:700;background:#fee2e2;display:inline-block;padding:2px 10px;border-radius:10px}\n"
           ".cert-text{font-size:13px;line-height:1.7;color:#334155;margin:16px 0}\n"
           ".sigs{display:flex;justify-content:space-between;margin-top:36px;padding-top:16px;border-top:1px solid #e2e8f0}\n"
           ".sig-line{border-top:1.5px solid #334155;padding-top:6px;font-size:11px;color:#64748b;text-align:center;width:140px}\n"
           "@media print{body{background:none;padding:0}.card{box-shadow:none}button{display:none}}</style></head><body>\n"
           "<div class=\"card\"><div class=\"header\"><h1>HOSTEL ACCOMADATION MANAGEMENT SYSTEM</h1><p>Official Document &mdash; Confidential</p></div>\n"
           "<div class=\"cert-title\">NO-DUES CLEARANCE CERTIFICATE</div><div class=\"body\">\n"
        << "<table>"
        << "<tr><td>Student Name</td><td>" << esc(name) << "</td></tr>"
        << "<tr><td>USN / Roll No.</td><td>" << esc(usn) << "</td></tr>"
        << "<tr><td>Department</td><td>" << esc(dept) << "</td></tr>"
        << "<tr><td>Semester</td><td>" << esc(sem) << "</td></tr>"
        << "<tr><td>Room Assigned</td><td>" << esc(roomInfo.isEmpty() ? "Not allocated" : roomInfo) << "</td></tr>"
        << "<tr><td>Guardian Name</td><td>" << esc(guardian) << "</td></tr>"
        << "<tr><td>Guardian Phone</td><td>" << esc(guardianPhone) << "</td></tr>"
        << "<tr><td>Outstanding Dues</td><td><span class=\"" << (cleared ? "cleared" : "outstanding") << "\">" << esc(duesText) << "</span></td></tr>"
        << "<tr><td>Certificate Date</td><td>" << esc(today) << "</td></tr>"
        << "</table>"
        << "<p class=\"cert-text\">This is to certify that the above-named student has "
        << (cleared ? "<b>cleared all hostel dues</b>" : "<b>OUTSTANDING dues as noted above</b>")
        << " as on the date of issue. This certificate is issued for the purpose of official records and is subject to warden verification.</p>"
        << "<div class=\"sigs\"><div class=\"sig-line\">Student Signature</div><div class=\"sig-line\">Accounts Office</div><div class=\"sig-line\">Warden / HM</div></div>"
        << "</div></div>\n"
        << "<p style=\"text-align:center;margin-top:16px\">"
        << "<button onclick=\"window.print()\" style=\"padding:8px 20px;background:#1e40af;color:#fff;border:none;border-radius:8px;cursor:pointer;font-size:12px;\">&#128424; Print Certificate</button>"
        << "</p></body></html>\n";

    saveDocument(this, "Save No-Dues Certificate", QString("NoDues-%1").arg(usn), html);
}

// ============================================================
// BULK CSV IMPORT — students
// ============================================================
void StarterWindow::importStudentsCsv() {
    if (!requireAdmin("import students via CSV")) return;

    const QString path = QFileDialog::getOpenFileName(
        this, "Import Students CSV", QString(), "CSV files (*.csv);;All files (*)");
    if (path.isEmpty()) return;

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::critical(this, "Import CSV", "Could not open file:\n" + file.errorString());
        return;
    }
    QTextStream in(&file);
    in.setEncoding(QStringConverter::Utf8);

    QStringList headers;
    if (!in.atEnd()) {
        headers = in.readLine().trimmed().split(',');
        for (int i = 0; i < headers.size(); ++i)
            headers[i] = headers[i].trimmed().remove('"').toLower();
    }
    const QStringList requiredHeaders = {"full_name","usn","phone","department","semester","guardian_name","admission_date"};
    for (const QString &req : requiredHeaders) {
        if (!headers.contains(req)) {
            QMessageBox::critical(this, "Import CSV",
                QString("Required column '%1' not found.\n\nExpected header:\nfull_name,usn,phone,email,department,semester,gender,date_of_birth,address,guardian_name,guardian_phone,admission_date,status").arg(req));
            return;
        }
    }

    auto colIdx = [&headers](const QString &name) -> int { return headers.indexOf(name); };

    struct StudentRow {
        QString fullName, usn, phone, email, dept, sem, gender, dob, address, guardianName, guardianPhone, admDate, status;
    };
    QVector<StudentRow> rows;
    int lineNo = 1;
    QStringList parseErrors;

    while (!in.atEnd()) {
        ++lineNo;
        const QString line = in.readLine().trimmed();
        if (line.isEmpty()) continue;

        QStringList fields;
        QString field;
        bool inQuote = false;
        for (int i = 0; i < line.size(); ++i) {
            const QChar c = line[i];
            if (c == '"' && inQuote && i + 1 < line.size() && line.at(i+1) == '"') {
                field += c;
                ++i;
            } else if (c == '"') { inQuote = !inQuote; }
            else if (c == ',' && !inQuote) { fields << field.trimmed(); field.clear(); }
            else { field += c; }
        }
        fields << field.trimmed();
        if (inQuote || fields.size() != headers.size()) {
            parseErrors << QString("Line %1: check the number of columns and closing quotes.").arg(lineNo);
            continue;
        }

        auto f = [&fields](int idx) -> QString {
            if (idx < 0 || idx >= fields.size()) return {};
            return fields.at(idx).trimmed();
        };

        StudentRow r;
        r.fullName     = f(colIdx("full_name"));
        r.usn          = f(colIdx("usn"));
        r.phone        = f(colIdx("phone"));
        r.email        = f(colIdx("email"));
        r.dept         = f(colIdx("department"));
        r.sem          = f(colIdx("semester"));
        r.gender       = colIdx("gender") >= 0 ? f(colIdx("gender")) : "PREFER_NOT_TO_SAY";
        r.dob          = f(colIdx("date_of_birth"));
        r.address      = f(colIdx("address"));
        r.guardianName = f(colIdx("guardian_name"));
        r.guardianPhone= f(colIdx("guardian_phone"));
        r.admDate      = f(colIdx("admission_date"));
        r.status       = colIdx("status") >= 0 ? f(colIdx("status")) : "ACTIVE";

        QString problem = PersonValidation::student(r.fullName, r.usn, r.phone, r.email, r.dept, r.guardianName, r.guardianPhone);
        const QDate admitted = QDate::fromString(r.admDate, Qt::ISODate);
        const QDate born = QDate::fromString(r.dob, Qt::ISODate);
        const QStringList genders = {"MALE","FEMALE","OTHER","PREFER_NOT_TO_SAY"};
        const QStringList statuses = {"ACTIVE","INACTIVE","GRADUATED","WITHDRAWN"};
        if (problem.isEmpty() && (!admitted.isValid() || (!r.dob.isEmpty() && (!born.isValid() || born > admitted))))
            problem = "Please enter valid dates (YYYY-MM-DD), with birth on or before admission.";
        if (problem.isEmpty() && !StudyYear::fromSemester(r.sem.toInt()))
            problem = "Please enter a semester from 1 to 8.";
        if (problem.isEmpty() && (!genders.contains(r.gender.toUpper()) || !statuses.contains(r.status.toUpper())))
            problem = "Please enter a valid gender and student status.";
        if (!problem.isEmpty()) {
            parseErrors << QString("Line %1: %2").arg(lineNo).arg(problem);
            continue;
        }
        rows << r;
    }
    file.close();

    if (rows.isEmpty()) {
        QMessageBox::warning(this, "Import CSV",
            QString("No valid rows found.\n\n%1").arg(parseErrors.join('\n')));
        return;
    }

    const auto reply = QMessageBox::question(this, "Import CSV",
        QString("Found %1 valid student rows%2.\n\nProceed with import?")
            .arg(rows.size())
            .arg(parseErrors.isEmpty() ? "" : QString(" (%1 invalid rows skipped)\n%2").arg(parseErrors.size()).arg(parseErrors.mid(0, 10).join('\n'))),
        QMessageBox::Yes | QMessageBox::No);
    if (reply != QMessageBox::Yes) return;

    int inserted = 0, skipped = 0;
    QStringList skipList;
    QString error;

    const bool ok = withDb([&](sql::Connection &c) {
        c.setAutoCommit(false);
        for (const StudentRow &r : rows) {
            std::unique_ptr<sql::PreparedStatement> check(c.prepareStatement(
                "SELECT COUNT(*) AS cnt FROM students WHERE usn=?"));
            check->setString(1, utf8(r.usn));
            std::unique_ptr<sql::ResultSet> ck(check->executeQuery());
            if (ck->next() && ck->getUInt64("cnt") > 0) {
                skipList << QString("USN '%1'").arg(r.usn);
                ++skipped; continue;
            }
            std::unique_ptr<sql::PreparedStatement> ins(c.prepareStatement(
                "INSERT INTO students(full_name,usn,phone,email,department,semester,gender,"
                "date_of_birth,address,guardian_name,guardian_phone,admission_date,status,academic_year) "
                "VALUES(?,?,?,?,?,?,?,?,?,?,?,?,?,?)"));
            ins->setString(1, utf8(r.fullName));
            ins->setString(2, utf8(r.usn));
            ins->setString(3, utf8(r.phone));
            if (r.email.isEmpty()) ins->setNull(4, sql::DataType::VARCHAR); else ins->setString(4, utf8(r.email));
            ins->setString(5, utf8(r.dept));
            ins->setInt(6, r.sem.toInt());
            const QStringList validGenders = {"MALE","FEMALE","OTHER","PREFER_NOT_TO_SAY"};
            const QString gUp = r.gender.toUpper();
            ins->setString(7, utf8(validGenders.contains(gUp) ? gUp : "PREFER_NOT_TO_SAY"));
            if (r.dob.isEmpty()) ins->setNull(8, sql::DataType::DATE); else ins->setString(8, utf8(r.dob));
            if (r.address.isEmpty()) ins->setNull(9, sql::DataType::VARCHAR); else ins->setString(9, utf8(r.address));
            ins->setString(10, utf8(r.guardianName));
            if (r.guardianPhone.isEmpty()) ins->setNull(11, sql::DataType::VARCHAR); else ins->setString(11, utf8(r.guardianPhone));
            ins->setString(12, utf8(r.admDate));
            const QStringList validStatus = {"ACTIVE","INACTIVE","GRADUATED","WITHDRAWN"};
            const QString sUp = r.status.toUpper();
            ins->setString(13, utf8(validStatus.contains(sUp) ? sUp : "ACTIVE"));
            ins->setInt(14, StudyYear::fromSemester(r.sem.toInt()));
            ins->executeUpdate();
            ++inserted;
        }
        c.commit();
        c.setAutoCommit(true);
    }, &error);

    if (!ok) { QMessageBox::critical(this, "Import CSV", "Import failed:\n" + error); return; }

    loadStudents();
    statusLabel_->setText(QString("CSV Import: %1 inserted, %2 skipped.").arg(inserted).arg(skipped));
    QMessageBox::information(this, "Import CSV",
        QString("Import complete!\n\n• %1 students added\n• %2 skipped (duplicate USN)%3")
            .arg(inserted).arg(skipped)
            .arg(skipList.isEmpty() ? "" : "\n\nSkipped:\n" + skipList.join('\n')));
}

// ============================================================
// DATABASE BACKUP — SQL row-by-row export
// ============================================================
void StarterWindow::backupDatabase() {
    if (!requireAdmin("backup the database")) return;

    const QString savePath = QFileDialog::getSaveFileName(
        this, "Save Database Backup",
        QString("hostel_backup_%1.sql").arg(QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss")),
        "SQL files (*.sql);;All files (*)");
    if (savePath.isEmpty()) return;

    QString host, user, dbName, port;
    try {
        auto cfg = DatabaseConfig::load();
        host = cfg.host; user = cfg.username;
        dbName = cfg.databaseName; port = QString::number(cfg.port);
    } catch (...) {
        QMessageBox::critical(this, "Backup", "Could not read database configuration."); return;
    }

    const QStringList tables = {"users","app_users","students","rooms","allocations","fee_charges","payments",
                                 "payment_allocations","complaints","visitors","visitor_entries",
                                 "leave_requests","room_transfers","app_login_audit","app_user_audit_log",
                                 "payment_audit_log","attendance_records","academic_records","smtp_settings",
                                 "email_notifications_log"};

    QSaveFile file(savePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::critical(this, "Backup", "Could not open file:\n" + file.errorString()); return;
    }

    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);
    const QString ts = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss");
    out << "-- HOSTEL ACCOMADATION MANAGEMENT SYSTEM Database Backup\n-- Generated: " << ts
        << "\n-- Database: " << dbName << " @ " << host << ":" << port << "\n\n"
        << "SET NAMES utf8mb4;\nSET FOREIGN_KEY_CHECKS=0;\n\n";

    QString error;
    const bool ok = withDb([&](sql::Connection &c) {
        for (const QString &table : tables) {
            try {
                // Describe columns
                std::unique_ptr<sql::Statement> desSt(c.createStatement());
                std::unique_ptr<sql::ResultSet> desRs(desSt->executeQuery(
                    ("DESCRIBE `" + table + "`").toStdString()));
                QStringList cols;
                while (desRs->next()) {
                    const QString extra = qstr(desRs->getString("Extra"));
                    if (!extra.contains("STORED GENERATED", Qt::CaseInsensitive)
                        && !extra.contains("VIRTUAL GENERATED", Qt::CaseInsensitive))
                        cols << qstr(desRs->getString("Field"));
                }

                // Get row count
                std::unique_ptr<sql::Statement> cntSt(c.createStatement());
                std::unique_ptr<sql::ResultSet> cntRs(cntSt->executeQuery(
                    ("SELECT COUNT(*) AS cnt FROM `" + table + "`").toStdString()));
                long long cnt = 0;
                if (cntRs->next()) cnt = cntRs->getInt64("cnt");

                out << "-- Table: " << table << " (" << cnt << " rows)\n";
                if (cnt == 0) { out << "\n"; continue; }

                std::unique_ptr<sql::Statement> dataSt(c.createStatement());
                std::unique_ptr<sql::ResultSet> dataRs(dataSt->executeQuery(
                    ("SELECT * FROM `" + table + "`").toStdString()));
                while (dataRs->next()) {
                    QStringList vals;
                    for (const QString &col : cols) {
                        if (dataRs->isNull(utf8(col))) {
                            vals << "NULL";
                        } else {
                            QString v = qstr(dataRs->getString(utf8(col)));
                            v.replace('\\', "\\\\");
                            v.replace('\'', "\\'");
                            v.replace('\n', "\\n");
                            v.replace('\r', "\\r");
                            vals << QString("'%1'").arg(v);
                        }
                    }
                    out << "INSERT INTO `" << table << "` (`" << cols.join("`,`")
                        << "`) VALUES (" << vals.join(',') << ");\n";
                }
                out << "\n";
            } catch (const sql::SQLException &e) {
                throw std::runtime_error((QString("Could not export table %1: %2").arg(table, QString::fromUtf8(e.what()))).toStdString());
            }
        }
    }, &error);

    out << "SET FOREIGN_KEY_CHECKS=1;\n-- End of backup\n";
    out.flush();
    if (out.status() != QTextStream::Ok) {
        QMessageBox::critical(this, "Backup", "Could not write the complete SQL backup.");
        return;
    }
    if (!ok) {
        file.cancelWriting();
        QMessageBox::critical(this, "Backup",
            QString("Backup failed; no backup file was published.\n\n%1").arg(error));
        return;
    } else {
        if (!file.commit()) {
            QMessageBox::critical(this, "Backup", "Could not finalize the backup file:\n" + file.errorString());
            return;
        }
        QMessageBox::information(this, "Backup",
            QString("Database backup saved!\n%1").arg(savePath));
    }
    statusLabel_->setText("Database backup saved: " + savePath);
}

// ============================================================
// MESS MENU PLANNER — weekly meal plan dialog
// ============================================================
void StarterWindow::showMessMenuPlanner() {
    if (!requireStaffOrAdmin("view and manage the mess menu")) return;

    QDialog dlg(this);
    dlg.setWindowTitle("Weekly Mess Menu Planner");
    dlg.resize(920, 640);

    auto *mainLay = new QVBoxLayout(&dlg);
    mainLay->setContentsMargins(20, 16, 20, 16);
    mainLay->setSpacing(10);

    auto *titleLbl = new QLabel("Mess Menu Planner", &dlg);
    titleLbl->setStyleSheet("font-size:14pt; font-weight:800;");
    auto *subLbl = new QLabel("Plan breakfast, lunch, snacks and dinner for each day of the week.", &dlg);
    subLbl->setStyleSheet("color:#94a3b8; font-size:9pt;");
    mainLay->addWidget(titleLbl);
    mainLay->addWidget(subLbl);

    const QStringList days  = {"Monday","Tuesday","Wednesday","Thursday","Friday","Saturday","Sunday"};
    const QStringList meals = {"Breakfast","Lunch","Snacks","Dinner"};

    QSettings settings("HostelOS", "MessMenu");

    auto *scrollArea = new QScrollArea(&dlg);
    scrollArea->setWidgetResizable(true);
    auto *gridWidget = new QWidget(scrollArea);
    auto *grid = new QGridLayout(gridWidget);
    grid->setSpacing(8);

    grid->addWidget(new QLabel("Day"), 0, 0);
    for (int m = 0; m < meals.size(); ++m) {
        auto *hdr = new QLabel(meals[m]);
        hdr->setStyleSheet("font-weight:700; padding:4px;");
        hdr->setAlignment(Qt::AlignCenter);
        grid->addWidget(hdr, 0, m + 1);
        grid->setColumnStretch(m + 1, 1);
    }

    QVector<QVector<QLineEdit*>> cells(days.size(), QVector<QLineEdit*>(meals.size()));
    for (int d = 0; d < days.size(); ++d) {
        auto *dayLbl = new QLabel(days[d]);
        dayLbl->setStyleSheet("font-weight:700; padding:4px; min-width:80px;");
        grid->addWidget(dayLbl, d + 1, 0);
        for (int m = 0; m < meals.size(); ++m) {
            auto *edit = new QLineEdit();
            edit->setText(settings.value(days[d] + "/" + meals[m]).toString());
            edit->setPlaceholderText("Enter menu…");
            grid->addWidget(edit, d + 1, m + 1);
            cells[d][m] = edit;
        }
    }
    scrollArea->setWidget(gridWidget);
    mainLay->addWidget(scrollArea, 1);

    auto *btnRow = new QHBoxLayout;
    auto *presetBtn = new QPushButton("Apply Sample Menu", &dlg);
    presetBtn->setObjectName("secondaryAction");
    presetBtn->setCursor(Qt::PointingHandCursor);
    auto *dietBtn = new QPushButton("🥗  Dietary & Attendance", &dlg);
    dietBtn->setObjectName("secondaryAction");
    dietBtn->setCursor(Qt::PointingHandCursor);
    connect(dietBtn, &QPushButton::clicked, this, [this] { showDietaryAndAttendanceDialog(); });
    auto *exportBtn = new QPushButton("Export Menu", &dlg);
    exportBtn->setObjectName("secondaryAction");
    exportBtn->setCursor(Qt::PointingHandCursor);
    auto *saveBtn = new QPushButton("Save Menu", &dlg);
    saveBtn->setObjectName("primaryAction");
    saveBtn->setCursor(Qt::PointingHandCursor);
    auto *closeBtn = new QPushButton("Close", &dlg);
    closeBtn->setObjectName("ghostAction");
    btnRow->addWidget(presetBtn);
    btnRow->addWidget(dietBtn);
    btnRow->addWidget(exportBtn);
    btnRow->addStretch(1);
    btnRow->addWidget(closeBtn);
    btnRow->addWidget(saveBtn);
    mainLay->addLayout(btnRow);

    const QVector<QVector<QString>> preset = {
        {"Idli Sambar & Chutney",       "Rice, Dal, Sabzi, Roti",            "Tea & Biscuits",  "Chapati, Paneer Curry, Dal"},
        {"Poha & Chai",                 "Chole Rice, Salad, Papad",          "Samosa & Juice",  "Rajma Rice, Raita, Roti"},
        {"Upma & Coffee",               "Veg Pulao, Raita, Pickle",          "Kachori & Chai",  "Dal Tadka, Rice, Sabzi, Roti"},
        {"Dosa, Sambar & Chutney",      "Jeera Rice, Dal Makhani, Salad",    "Dhokla & Chai",   "Kadhi Pakora, Rice, Roti"},
        {"Paratha, Curd & Pickle",      "Matar Paneer, Rice, Roti",          "Puffed Rice Mix", "Veg Biryani, Salan, Raita"},
        {"Bread, Butter & Cornflakes",  "Special Pulao, Kabab, Chutney",     "Cake & Drink",    "Butter Naan, Dal Fry, Halwa"},
        {"Puri Bhaji & Halwa",          "Khichdi, Kadhi, Papad, Pickle",     "Fruits & Lassi",  "Biryani, Raita, Kheer"},
    };

    QObject::connect(presetBtn, &QPushButton::clicked, &dlg, [&cells, &preset, &days, &meals]() {
        for (int d = 0; d < days.size() && d < preset.size(); ++d)
            for (int m = 0; m < meals.size() && m < (int)preset[d].size(); ++m)
                cells[d][m]->setText(preset[d][m]);
    });

    QObject::connect(saveBtn, &QPushButton::clicked, &dlg, [&cells, &days, &meals, &settings, &dlg]() {
        for (int d = 0; d < days.size(); ++d)
            for (int m = 0; m < meals.size(); ++m)
                settings.setValue(days[d] + "/" + meals[m], cells[d][m]->text());
        settings.sync();
        QMessageBox::information(&dlg, "Mess Menu", "Menu saved successfully!");
    });

    QObject::connect(exportBtn, &QPushButton::clicked, &dlg, [&cells, &days, &meals, &dlg]() {
        QString html;
        QTextStream out(&html);
        out << "<!doctype html><html><head><meta charset=\"utf-8\"><title>Hostel Mess Menu</title>\n"
               "<style>body{font-family:Arial,sans-serif;background:#f8fafc;padding:32px;color:#0f172a}\n"
               "h1{text-align:center;color:#1e40af;margin-bottom:4px}p{text-align:center;color:#64748b;margin-bottom:24px}\n"
               "table{width:100%;border-collapse:collapse;box-shadow:0 2px 12px rgba(0,0,0,.08)}\n"
               "th{background:#1e40af;color:#fff;padding:12px 16px;font-size:13px}\n"
               "td{padding:11px 14px;border:1px solid #e2e8f0;font-size:12px}\n"
               "tr:nth-child(even) td{background:#f1f5f9}td:first-child{font-weight:700;color:#1e40af;background:#eff6ff}\n"
               "@media print{body{background:none}}</style></head><body>\n"
               "<h1>Hostel Weekly Mess Menu</h1><p>Generated by HOSTEL ACCOMADATION MANAGEMENT SYSTEM &mdash; "
            << QDate::currentDate().toString("MMMM yyyy")
            << "</p><table><tr><th>Day</th>";
        for (const QString &m : meals) out << "<th>" << m.toHtmlEscaped() << "</th>";
        out << "</tr>\n";
        for (int d = 0; d < days.size(); ++d) {
            out << "<tr><td>" << days[d].toHtmlEscaped() << "</td>";
            for (int m = 0; m < meals.size(); ++m)
                out << "<td>" << cells[d][m]->text().toHtmlEscaped() << "</td>";
            out << "</tr>\n";
        }
        out << "</table></body></html>\n";
        saveDocument(&dlg, "Export Mess Menu", "MessMenu-" + QDate::currentDate().toString("yyyy-MM"), html);
    });

    QObject::connect(closeBtn, &QPushButton::clicked, &dlg, &QDialog::accept);
    dlg.exec();
}

// ============================================================
// VISUAL BED LAYOUT — interactive matrix view
// ============================================================
void StarterWindow::showVisualBedLayout() {
    if (!requireStaffOrAdmin("view the room bed layout")) return;

    QDialog dlg(this);
    dlg.setWindowTitle("Visual Bed Layout");
    dlg.resize(1060, 680);

    auto *mainLay = new QVBoxLayout(&dlg);
    mainLay->setContentsMargins(18, 14, 18, 14);
    mainLay->setSpacing(10);

    auto *titleLbl = new QLabel("Bed & Room Layout View", &dlg);
    titleLbl->setStyleSheet("font-size:13pt; font-weight:800;");
    auto *subLbl = new QLabel("Visual occupancy matrix. Filter by Block and Floor.", &dlg);
    subLbl->setStyleSheet("color:#94a3b8; font-size:9pt;");
    mainLay->addWidget(titleLbl);
    mainLay->addWidget(subLbl);

    auto *filterRow = new QHBoxLayout;
    auto *blockCombo = new QComboBox(&dlg);
    blockCombo->addItem("All Blocks");
    auto *floorCombo = new QComboBox(&dlg);
    floorCombo->addItem("All Floors");
    auto *refreshBtn = new QPushButton("Refresh", &dlg);
    refreshBtn->setObjectName("secondaryAction");
    refreshBtn->setCursor(Qt::PointingHandCursor);

    auto *legAvail = new QLabel("  Available", &dlg);
    legAvail->setStyleSheet("background:#10b981;color:#fff;font-size:8pt;font-weight:700;border-radius:6px;padding:2px 8px;");
    auto *legFull = new QLabel("  Occupied / Full", &dlg);
    legFull->setStyleSheet("background:#3b82f6;color:#fff;font-size:8pt;font-weight:700;border-radius:6px;padding:2px 8px;");
    auto *legMaint = new QLabel("  Maintenance", &dlg);
    legMaint->setStyleSheet("background:#f59e0b;color:#fff;font-size:8pt;font-weight:700;border-radius:6px;padding:2px 8px;");

    filterRow->addWidget(new QLabel("Block:", &dlg));
    filterRow->addWidget(blockCombo);
    filterRow->addWidget(new QLabel("Floor:", &dlg));
    filterRow->addWidget(floorCombo);
    filterRow->addWidget(refreshBtn);
    filterRow->addStretch(1);
    filterRow->addWidget(legAvail);
    filterRow->addWidget(legFull);
    filterRow->addWidget(legMaint);
    mainLay->addLayout(filterRow);

    auto *scrollArea = new QScrollArea(&dlg);
    scrollArea->setWidgetResizable(true);
    auto *gridContainer = new QWidget(scrollArea);
    auto *gridLayout = new QGridLayout(gridContainer);
    gridLayout->setSpacing(8);
    gridLayout->setContentsMargins(8, 8, 8, 8);
    scrollArea->setWidget(gridContainer);
    mainLay->addWidget(scrollArea, 1);

    auto *statusLbl = new QLabel("Loading…", &dlg);
    statusLbl->setStyleSheet("color:#94a3b8;font-size:8.5pt;");
    mainLay->addWidget(statusLbl);

    auto *closBtn = new QPushButton("Close", &dlg);
    closBtn->setObjectName("ghostAction");
    closBtn->setCursor(Qt::PointingHandCursor);
    QObject::connect(closBtn, &QPushButton::clicked, &dlg, &QDialog::accept);
    mainLay->addWidget(closBtn, 0, Qt::AlignRight);

    struct RoomCell {
        QString roomNumber, block, status, roomType;
        int capacity, occupied, floor;
    };
    QVector<RoomCell> allRooms;

    withDb([&](sql::Connection &c) {
        std::unique_ptr<sql::Statement> st(c.createStatement());
        std::unique_ptr<sql::ResultSet> rs(st->executeQuery(
            "SELECT room_number, block_name, floor, room_type, capacity, occupied_beds, status "
            "FROM rooms WHERE is_active=TRUE ORDER BY block_name, floor, room_number"));
        QSet<QString> blocks;
        QSet<int> floors;
        while (rs->next()) {
            RoomCell cell;
            cell.roomNumber = qstr(rs->getString("room_number"));
            cell.block      = qstr(rs->getString("block_name"));
            cell.floor      = rs->getInt("floor");
            cell.roomType   = qstr(rs->getString("room_type"));
            cell.capacity   = rs->getInt("capacity");
            cell.occupied   = rs->getInt("occupied_beds");
            cell.status     = qstr(rs->getString("status"));
            allRooms << cell;
            blocks << cell.block;
            floors << cell.floor;
        }
        QStringList blockList = blocks.values();
        std::sort(blockList.begin(), blockList.end());
        for (const QString &b : blockList) blockCombo->addItem(b);
        QList<int> floorList = floors.values();
        std::sort(floorList.begin(), floorList.end());
        for (int fl : floorList) floorCombo->addItem(QString("Floor %1").arg(fl), fl);
    }, nullptr);

    auto rebuildGrid = [&]() {
        QLayoutItem *child;
        while ((child = gridLayout->takeAt(0)) != nullptr) {
            if (child->widget()) child->widget()->deleteLater();
            delete child;
        }

        const QString filterBlock = (blockCombo->currentIndex() == 0) ? QString() : blockCombo->currentText();
        const bool allFloors = (floorCombo->currentIndex() == 0);
        const int filterFloor = allFloors ? -1 : floorCombo->currentData().toInt();

        int col = 0, row = 0;
        const int maxCols = 6;
        int shown = 0;

        for (const RoomCell &rc : allRooms) {
            if (!filterBlock.isEmpty() && rc.block != filterBlock) continue;
            if (!allFloors && rc.floor != filterFloor) continue;

            QString bg, fg, border;
            const QString sUp = rc.status.toUpper();
            if (sUp == "AVAILABLE") { bg = "#0d2e1a"; fg = "#10b981"; border = "#10b981"; }
            else if (sUp == "FULL")  { bg = "#0d1b3e"; fg = "#3b82f6"; border = "#3b82f6"; }
            else                     { bg = "#2d1a06"; fg = "#f59e0b"; border = "#f59e0b"; }

            auto *card = new QFrame(gridContainer);
            card->setFixedSize(155, 134);
            card->setStyleSheet(QString(
                "QFrame{background:%1;border:1.5px solid %2;border-radius:10px;}").arg(bg, border));

            auto *cardLay = new QVBoxLayout(card);
            cardLay->setContentsMargins(9, 8, 9, 8);
            cardLay->setSpacing(2);

            auto *roomLbl = new QLabel(rc.block + " - " + rc.roomNumber, card);
            roomLbl->setStyleSheet(QString("color:%1;font-weight:700;font-size:10pt;").arg(fg));

            auto *typeLbl = new QLabel(rc.roomType, card);
            typeLbl->setStyleSheet("color:#64748b;font-size:8pt;");

            auto *bedRow = new QHBoxLayout;
            bedRow->setSpacing(3);
            for (int b = 0; b < qMin(rc.capacity, 8); ++b) {
                auto *dot = new QLabel(card);
                dot->setFixedSize(10, 10);
                dot->setStyleSheet(QString("background:%1;border-radius:5px;")
                    .arg(b < rc.occupied ? border : "#1e293b"));
                bedRow->addWidget(dot);
            }
            bedRow->addStretch(1);

            auto *occLbl = new QLabel(
                QString("%1/%2 beds").arg(rc.occupied).arg(rc.capacity), card);
            occLbl->setStyleSheet(QString("color:%1;font-size:8.5pt;").arg(
                rc.occupied >= rc.capacity ? "#f87171" : "#94a3b8"));

            auto *inspectBtn = new QPushButton("View & Allocate", card);
            inspectBtn->setStyleSheet("background:rgba(255,255,255,0.08);color:#93c5fd;border:1px solid #3b82f6;border-radius:4px;font-size:7.5pt;font-weight:700;padding:2px 4px;");
            inspectBtn->setCursor(Qt::PointingHandCursor);
            QObject::connect(inspectBtn, &QPushButton::clicked, &dlg, [this, rc]() {
                showRoomDetailsDialog(rc.roomNumber, rc.block);
            });

            cardLay->addWidget(roomLbl);
            cardLay->addWidget(typeLbl);
            cardLay->addLayout(bedRow);
            cardLay->addWidget(occLbl);
            cardLay->addWidget(inspectBtn);

            gridLayout->addWidget(card, row, col);
            if (++col >= maxCols) { col = 0; ++row; }
            ++shown;
        }
        gridLayout->setRowStretch(row + 1, 1);
        statusLbl->setText(QString("Showing %1 rooms.").arg(shown));
    };

    rebuildGrid();
    QObject::connect(blockCombo, &QComboBox::currentIndexChanged, &dlg, [&rebuildGrid](int) { rebuildGrid(); });
    QObject::connect(floorCombo, &QComboBox::currentIndexChanged, &dlg, [&rebuildGrid](int) { rebuildGrid(); });
    QObject::connect(refreshBtn, &QPushButton::clicked, &dlg, [&rebuildGrid] { rebuildGrid(); });

    dlg.exec();
}

// ============================================================
// DATABASE RESTORE — in-app 1-click restore utility
// ============================================================
void StarterWindow::restoreDatabase() {
    if (!requireAdmin("restore the database")) return;

    const QString path = QFileDialog::getOpenFileName(
        this, "Select SQL Backup to Restore", QString(), "SQL Backup files (*.sql);;All files (*)");
    if (path.isEmpty()) return;

    QFileInfo fi(path);
    // Avoid reading an unbounded file into memory through the UI. Large restores
    // should use the documented external MySQL tooling instead.
    constexpr qint64 maximumRestoreBytes = 100LL * 1024LL * 1024LL;
    if (!fi.isFile() || fi.size() <= 0 || fi.size() > maximumRestoreBytes) {
        QMessageBox::warning(this, "Restore Database",
            "Choose a non-empty SQL backup smaller than 100 MB. For larger backups, use MySQL's command-line restore tool.");
        return;
    }

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::critical(this, "Restore Database", "Could not open SQL file:\n" + file.errorString());
        return;
    }

    const qint64 fileSizeKb = fi.size() / 1024;

    const auto reply = QMessageBox::warning(
        this, "⚠️ Confirm Database Restore",
        QString("Are you sure you want to restore the database from this backup?\n\n"
                "File: %1\nSize: %2 KB\n\n"
                "WARNING: This replaces the records in the connected database. The matching hostel schema must already exist; table definitions are not included in this backup.\n\n"
                "Do you want to proceed?").arg(path).arg(fileSizeKb),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);

    if (reply != QMessageBox::Yes) return;

    QTextStream in(&file);
    in.setEncoding(QStringConverter::Utf8);
    const QString allSql = in.readAll();
    file.close();

    const QSet<QString> backupTables = {
        "users", "app_users", "students", "rooms", "allocations", "fee_charges", "payments",
        "payment_allocations", "complaints", "visitors", "visitor_entries", "leave_requests",
        "room_transfers", "app_login_audit", "app_user_audit_log", "payment_audit_log",
        "attendance_records", "academic_records", "smtp_settings", "email_notifications_log"
    };
    QSet<QString> declaredTables;
    const auto tableMarker = QRegularExpression(QStringLiteral("-- Table:\\s*([A-Za-z0-9_]+)"));
    auto markerIt = tableMarker.globalMatch(allSql);
    while (markerIt.hasNext()) declaredTables.insert(markerIt.next().captured(1).toLower());
    if (declaredTables != backupTables || !allSql.trimmed().endsWith("-- End of backup")) {
        QMessageBox::critical(this, "Invalid Backup",
            "This file does not contain a complete hostel backup. The database was not changed.");
        return;
    }

    QString error;
    int successCount = 0;
    const QSet<QString> allowedTables = {
        "users", "app_users", "students", "rooms", "allocations", "fee_charges",
        "payments", "payment_allocations", "complaints", "visitors", "visitor_entries",
        "leave_requests", "room_transfers", "app_login_audit", "app_user_audit_log",
        "payment_audit_log", "attendance_records", "academic_records", "smtp_settings",
        "email_notifications_log"
    };

    // This restore utility intentionally accepts only the INSERT-only format
    // emitted by the in-app backup plus two harmless session settings. Arbitrary
    // SQL files can contain DROP/CREATE/GRANT/FILE/USER statements and are not
    // executed by the GUI restore path.
    const bool ok = withDb([&](sql::Connection &c) {
        c.setAutoCommit(false);
        bool foreignKeyChecksDisabled = false;
        try {
            std::unique_ptr<sql::Statement> st(c.createStatement());
            st->execute("SET FOREIGN_KEY_CHECKS=0");
            foreignKeyChecksDisabled = true;

            // Replace existing rows so a restore is repeatable. Delete child tables
            // first, then load the backup with explicit primary keys.
            const QStringList deleteOrder = {
                "email_notifications_log", "smtp_settings", "academic_records", "attendance_records",
                "payment_audit_log", "app_user_audit_log", "app_login_audit", "room_transfers",
                "visitor_entries", "leave_requests", "complaints", "payment_allocations", "payments",
                "fee_charges", "allocations", "students", "rooms", "app_users", "users"
            };
            for (const QString &table : deleteOrder)
                st->execute(utf8("DELETE FROM `" + table + "`"));

            QString currentStmt;
            bool inSingleQuote = false;
            bool inDoubleQuote = false;
            bool inBacktick = false;

            auto executeAllowedStatement = [&](const QString &rawStatement) {
                QStringList cleaned;
                for (const QString &line : rawStatement.split('\n')) {
                    const QString trimmed = line.trimmed();
                    if (trimmed.startsWith("--") || trimmed.startsWith("/*") || trimmed.startsWith("*") || trimmed.startsWith("*/"))
                        continue;
                    cleaned << line;
                }
                const QString executable = cleaned.join('\n').trimmed();
                if (executable.isEmpty()) return;

                if (QRegularExpression(QStringLiteral("^SET\\s+NAMES\\s+utf8mb4\\s*$"), QRegularExpression::CaseInsensitiveOption).match(executable).hasMatch()) {
                    st->execute("SET NAMES utf8mb4");
                    ++successCount;
                    return;
                }
                if (QRegularExpression(QStringLiteral("^SET\\s+FOREIGN_KEY_CHECKS\\s*=\\s*[01]\\s*$"), QRegularExpression::CaseInsensitiveOption).match(executable).hasMatch()) {
                    // The restore routine owns this setting; ignore backup copies.
                    ++successCount;
                    return;
                }

                const auto insertMatch = QRegularExpression(
                    QStringLiteral("^INSERT\\s+INTO\\s+`?([A-Za-z0-9_]+)`?\\s*\\("),
                    QRegularExpression::CaseInsensitiveOption).match(executable);
                if (!insertMatch.hasMatch()) {
                    throw std::runtime_error("Backup contains a disallowed SQL statement. Only INSERT statements for known tables are accepted.");
                }
                const QString tableName = insertMatch.captured(1).toLower();
                if (!allowedTables.contains(tableName)) {
                    throw std::runtime_error((QString("Backup references a table not allowed by the restore utility: ") + tableName).toStdString());
                }
                st->execute(utf8(executable));
                ++successCount;
            };

            for (int i = 0; i < allSql.size(); ++i) {
                const QChar ch = allSql[i];
                if (ch == '\\' && (inSingleQuote || inDoubleQuote) && i + 1 < allSql.size()) {
                    currentStmt.append(ch);
                    currentStmt.append(allSql[++i]);
                    continue;
                }
                if (ch == '\'' && !inDoubleQuote && !inBacktick) inSingleQuote = !inSingleQuote;
                else if (ch == '"' && !inSingleQuote && !inBacktick) inDoubleQuote = !inDoubleQuote;
                else if (ch == '`' && !inSingleQuote && !inDoubleQuote) inBacktick = !inBacktick;

                if (ch == ';' && !inSingleQuote && !inDoubleQuote && !inBacktick) {
                    executeAllowedStatement(currentStmt);
                    currentStmt.clear();
                } else {
                    currentStmt.append(ch);
                }
            }
            if (currentStmt.trimmed() != "-- End of backup") {
                throw std::runtime_error("Backup is incomplete: final SQL statement is missing its semicolon.");
            }

            st->execute("SET FOREIGN_KEY_CHECKS=1");
            foreignKeyChecksDisabled = false;
            c.commit();
            c.setAutoCommit(true);
        } catch (...) {
            try { c.rollback(); } catch (...) {}
            try {
                if (foreignKeyChecksDisabled) {
                    std::unique_ptr<sql::Statement> reset(c.createStatement());
                    reset->execute("SET FOREIGN_KEY_CHECKS=1");
                }
            } catch (...) {}
            try { c.setAutoCommit(true); } catch (...) {}
            throw;
        }
    }, &error);

    if (!ok) {
        QMessageBox::critical(this, "Restore Failed",
            "Database restore was rolled back or could not be completed.\n\n" + error);
        return;
    }

    QMessageBox::information(this, "Restore Complete",
        QString("Database restore completed successfully!\n\nExecuted %1 SQL statements from:\n%2")
            .arg(successCount).arg(fi.fileName()));
    statusLabel_->setText("Database restored from " + fi.fileName());

    loadStudents();
    loadRooms();
    loadAllocations();
    loadPayments();
    loadComplaints();
    loadVisitors();
    loadLeaveRequests();
    refreshReports();
}

// ============================================================
// SYSTEM ALERTS & NOTIFICATION CENTER
// ============================================================
void StarterWindow::updateAlertBadge() {
    if (!alertsButton_) return;
    int totalAlerts = 0;
    withDb([&](sql::Connection &c) {
        try {
            std::unique_ptr<sql::Statement> st1(c.createStatement());
            std::unique_ptr<sql::ResultSet> rs1(st1->executeQuery(
                "SELECT COUNT(*) AS cnt FROM leave_requests l "
                "JOIN active_students s ON s.student_id=l.student_id "
                "WHERE l.status='PENDING'"));
            if (rs1->next()) totalAlerts += rs1->getInt("cnt");
        } catch (...) {}

        try {
            std::unique_ptr<sql::Statement> st2(c.createStatement());
            std::unique_ptr<sql::ResultSet> rs2(st2->executeQuery(
                "SELECT COUNT(*) AS cnt FROM complaints c "
                "JOIN active_students s ON s.student_id=c.student_id "
                "WHERE c.status IN ('SUBMITTED','PENDING','IN_PROGRESS') "
                "AND c.priority IN ('HIGH','URGENT')"));
            if (rs2->next()) totalAlerts += rs2->getInt("cnt");
        } catch (...) {}

        try {
            std::unique_ptr<sql::Statement> st3(c.createStatement());
            std::unique_ptr<sql::ResultSet> rs3(st3->executeQuery(
                "SELECT COUNT(*) AS cnt FROM payments p "
                "JOIN active_students s ON s.student_id=p.student_id "
                "WHERE p.status IN ('PENDING','UNPAID')"));
            if (rs3->next()) totalAlerts += rs3->getInt("cnt");
        } catch (...) {}
    }, nullptr);

    if (totalAlerts > 0) {
        alertsButton_->setText(QString("🔔  Alerts (%1)").arg(totalAlerts));
        alertsButton_->setStyleSheet("QPushButton{background:#b91c1c; color:#ffffff; font-weight:700; border-radius:6px; padding:5px 12px;} QPushButton:hover{background:#dc2626;}");
    } else {
        alertsButton_->setText("🔔  Alerts (0)");
        alertsButton_->setStyleSheet("");
    }
}

void StarterWindow::showAlertsCenter() {
    if (!requireStaffOrAdmin("view system alerts")) return;

    QDialog dlg(this);
    dlg.setWindowTitle("System Alerts & Action Center");
    dlg.resize(840, 560);

    auto *mainLay = new QVBoxLayout(&dlg);
    mainLay->setContentsMargins(20, 16, 20, 16);
    mainLay->setSpacing(12);

    auto *hdr = new QLabel("System Alerts & Action Center", &dlg);
    hdr->setStyleSheet(QString("font-size:14pt; font-weight:800; color:%1;")
        .arg(g_isDarkMode ? "#f8fafc" : "#0f172a"));
    auto *subHdr = new QLabel("Pending items requiring administrative attention.", &dlg);
    subHdr->setStyleSheet(QString("color:%1; font-size:9pt;")
        .arg(g_isDarkMode ? "#94a3b8" : "#475569"));
    mainLay->addWidget(hdr);
    mainLay->addWidget(subHdr);

    auto *alertTabs = new QTabWidget(&dlg);
    alertTabs->setTabPosition(QTabWidget::North);
    auto *alertTabBar = alertTabs->tabBar();
    alertTabBar->setVisible(true);
    alertTabBar->setExpanding(false);
    alertTabBar->setMinimumHeight(40);
    const QString tabText = g_isDarkMode ? "#cbd5e1" : "#334155";
    const QString tabBackground = g_isDarkMode ? "#1e293b" : "#ffffff";
    const QString tabBorder = g_isDarkMode ? "#334155" : "#cbd5e1";
    const QString selectedTabBackground = g_isDarkMode ? "#1d4ed8" : "#dbeafe";
    const QString selectedTabText = g_isDarkMode ? "#ffffff" : "#1e40af";
    const QString paneBackground = g_isDarkMode ? "#0f172a" : "#ffffff";
    alertTabs->setStyleSheet(QString(
        "QTabWidget::pane { background:%1; border:1px solid %2; border-radius:8px; }"
        "QTabBar::tab { min-height:30px; min-width:180px; padding:5px 12px; "
        "margin-right:5px; border:1px solid %2; border-radius:7px; "
        "background:%3; color:%4; font-weight:600; }"
        "QTabBar::tab:selected { background:%5; color:%6; border-color:#3b82f6; }"
        "QTabBar::tab:hover { border-color:#60a5fa; }")
        .arg(paneBackground, tabBorder, tabBackground, tabText, selectedTabBackground, selectedTabText));
    const QString emptyStateStyle = QString("color:%1; padding:8px; font-weight:600;")
        .arg(g_isDarkMode ? "#94a3b8" : "#64748b");
    auto makeEmptyState = [&emptyStateStyle](QWidget *parent, const QString &message) {
        auto *label = new QLabel(message, parent);
        label->setAlignment(Qt::AlignCenter);
        label->setStyleSheet(emptyStateStyle);
        label->setVisible(false);
        return label;
    };

    // Tab 1: Pending Leave Requests
    auto *leavePage = new QWidget(alertTabs);
    auto *leaveLay = new QVBoxLayout(leavePage);
    auto *leaveTable = new QTableWidget(leavePage);
    auto *leaveEmpty = makeEmptyState(leavePage, "No pending leave requests.");
    leaveTable->setColumnCount(5);
    leaveTable->setHorizontalHeaderLabels({"Student Name", "USN", "From Date", "To Date", "Reason"});
    styleTable(leaveTable);
    leaveLay->addWidget(leaveEmpty);
    leaveLay->addWidget(leaveTable);
    auto *leaveBtn = new QPushButton("Go to Leave Requests Tab", leavePage);
    leaveBtn->setObjectName("secondaryAction");
    connect(leaveBtn, &QPushButton::clicked, &dlg, [this, &dlg]() {
        if (mainTabs_) mainTabs_->setCurrentIndex(6);
        dlg.accept();
    });
    leaveLay->addWidget(leaveBtn, 0, Qt::AlignRight);
    alertTabs->addTab(leavePage, "🏃 Overdue Leaves");

    // Tab 2: Urgent Complaints
    auto *compPage = new QWidget(alertTabs);
    auto *compLay = new QVBoxLayout(compPage);
    auto *compTable = new QTableWidget(compPage);
    auto *compEmpty = makeEmptyState(compPage, "No urgent complaints need attention.");
    compTable->setColumnCount(5);
    compTable->setHorizontalHeaderLabels({"Student", "Category", "Priority", "Status", "Description"});
    styleTable(compTable);
    compLay->addWidget(compEmpty);
    compLay->addWidget(compTable);
    auto *compBtn = new QPushButton("Go to Complaints Tab", compPage);
    compBtn->setObjectName("secondaryAction");
    connect(compBtn, &QPushButton::clicked, &dlg, [this, &dlg]() {
        if (mainTabs_) mainTabs_->setCurrentIndex(4);
        dlg.accept();
    });
    compLay->addWidget(compBtn, 0, Qt::AlignRight);
    alertTabs->addTab(compPage, "🛠️ Urgent Complaints");

    // Tab 3: Pending Fees
    auto *feePage = new QWidget(alertTabs);
    auto *feeLay = new QVBoxLayout(feePage);
    auto *feeTable = new QTableWidget(feePage);
    auto *feeEmpty = makeEmptyState(feePage, "No pending or unpaid fees.");
    feeTable->setColumnCount(5);
    feeTable->setHorizontalHeaderLabels({"Student", "USN", "Amount Due", "Date", "Status"});
    styleTable(feeTable);
    feeLay->addWidget(feeEmpty);
    feeLay->addWidget(feeTable);
    auto *feeBtn = new QPushButton("Go to Payments Tab", feePage);
    feeBtn->setObjectName("secondaryAction");
    connect(feeBtn, &QPushButton::clicked, &dlg, [this, &dlg]() {
        if (mainTabs_) mainTabs_->setCurrentIndex(7);
        dlg.accept();
    });
    feeLay->addWidget(feeBtn, 0, Qt::AlignRight);
    alertTabs->addTab(feePage, "💳 Pending Dues");

    withDb([&](sql::Connection &c) {
        try {
            std::unique_ptr<sql::Statement> st(c.createStatement());
            std::unique_ptr<sql::ResultSet> rs(st->executeQuery(
                "SELECT s.full_name, s.usn, l.from_date, l.to_date, l.reason "
                "FROM leave_requests l JOIN active_students s ON s.student_id=l.student_id "
                "WHERE l.status='PENDING' ORDER BY l.applied_at ASC, l.leave_id ASC"));
            while (rs->next()) {
                int r = leaveTable->rowCount();
                leaveTable->insertRow(r);
                leaveTable->setItem(r, 0, new QTableWidgetItem(qstr(rs->getString("full_name"))));
                leaveTable->setItem(r, 1, new QTableWidgetItem(qstr(rs->getString("usn"))));
                leaveTable->setItem(r, 2, new QTableWidgetItem(qstr(rs->getString("from_date"))));
                leaveTable->setItem(r, 3, new QTableWidgetItem(qstr(rs->getString("to_date"))));
                leaveTable->setItem(r, 4, new QTableWidgetItem(qstr(rs->getString("reason"))));
            }
        } catch (...) {}

        try {
            std::unique_ptr<sql::Statement> st(c.createStatement());
            std::unique_ptr<sql::ResultSet> rs(st->executeQuery(
                "SELECT s.full_name, c.category, c.priority, c.status, c.description "
                "FROM complaints c JOIN active_students s ON s.student_id=c.student_id "
                "WHERE c.status IN ('SUBMITTED','PENDING','IN_PROGRESS') AND c.priority IN ('HIGH','URGENT') "
                "ORDER BY c.complaint_id DESC"));
            while (rs->next()) {
                int r = compTable->rowCount();
                compTable->insertRow(r);
                compTable->setItem(r, 0, new QTableWidgetItem(qstr(rs->getString("full_name"))));
                compTable->setItem(r, 1, new QTableWidgetItem(qstr(rs->getString("category"))));
                auto *prioItem = new QTableWidgetItem(qstr(rs->getString("priority")));
                prioItem->setForeground(QColor("#ef4444"));
                compTable->setItem(r, 2, prioItem);
                compTable->setItem(r, 3, new QTableWidgetItem(qstr(rs->getString("status"))));
                compTable->setItem(r, 4, new QTableWidgetItem(qstr(rs->getString("description"))));
            }
        } catch (...) {}

        try {
            std::unique_ptr<sql::Statement> st(c.createStatement());
            std::unique_ptr<sql::ResultSet> rs(st->executeQuery(
                "SELECT s.full_name, s.usn, p.amount, p.payment_date, p.status "
                "FROM payments p JOIN active_students s ON s.student_id=p.student_id "
                "WHERE p.status IN ('PENDING','UNPAID') ORDER BY p.payment_date DESC"));
            while (rs->next()) {
                int r = feeTable->rowCount();
                feeTable->insertRow(r);
                feeTable->setItem(r, 0, new QTableWidgetItem(qstr(rs->getString("full_name"))));
                feeTable->setItem(r, 1, new QTableWidgetItem(qstr(rs->getString("usn"))));
                feeTable->setItem(r, 2, new QTableWidgetItem("₹" + QString::number(rs->getDouble("amount"), 'f', 2)));
                feeTable->setItem(r, 3, new QTableWidgetItem(qstr(rs->getString("payment_date"))));
                feeTable->setItem(r, 4, new QTableWidgetItem(qstr(rs->getString("status"))));
            }
        } catch (...) {}
    }, nullptr);

    leaveEmpty->setVisible(leaveTable->rowCount() == 0);
    compEmpty->setVisible(compTable->rowCount() == 0);
    feeEmpty->setVisible(feeTable->rowCount() == 0);
    alertTabs->setTabText(0, QString("Pending Leaves (%1)").arg(leaveTable->rowCount()));
    alertTabs->setTabText(1, QString("Urgent Complaints (%1)").arg(compTable->rowCount()));
    alertTabs->setTabText(2, QString("Pending Dues (%1)").arg(feeTable->rowCount()));
    mainLay->addWidget(alertTabs, 1);

    auto *bottomRow = new QHBoxLayout;
    auto *closeBtn = new QPushButton("Close", &dlg);
    closeBtn->setObjectName("ghostAction");
    connect(closeBtn, &QPushButton::clicked, &dlg, &QDialog::accept);
    bottomRow->addStretch(1);
    bottomRow->addWidget(closeBtn);
    mainLay->addLayout(bottomRow);

    dlg.exec();
    updateAlertBadge();
}

// ============================================================
// ROOM INSPECTOR & DIRECT ALLOCATION DRILLDOWN
// ============================================================
void StarterWindow::showRoomDetailsDialog(const QString &roomNumber, const QString &block) {
    if (!requireStaffOrAdmin("view room details")) return;

    QDialog dlg(this);
    dlg.setWindowTitle(QString("Room Inspector — %1 - Room %2").arg(block, roomNumber));
    dlg.resize(680, 480);

    auto *lay = new QVBoxLayout(&dlg);
    lay->setContentsMargins(18, 16, 18, 16);
    lay->setSpacing(12);

    auto *title = new QLabel(QString("Block %1 &mdash; Room %2").arg(block, roomNumber), &dlg);
    title->setStyleSheet("font-size:14pt; font-weight:800; color:#60a5fa;");
    lay->addWidget(title);

    uint64_t roomId = 0;
    int capacity = 0, occupied = 0;
    QString roomType, status;

    withDb([&](sql::Connection &c) {
        std::unique_ptr<sql::PreparedStatement> st(c.prepareStatement(
            "SELECT room_id, capacity, occupied_beds, room_type, status FROM rooms WHERE room_number=? AND block_name=?"));
        st->setString(1, utf8(roomNumber));
        st->setString(2, utf8(block));
        std::unique_ptr<sql::ResultSet> rs(st->executeQuery());
        if (rs->next()) {
            roomId = rs->getUInt64("room_id");
            capacity = rs->getInt("capacity");
            occupied = rs->getInt("occupied_beds");
            roomType = qstr(rs->getString("room_type"));
            status = qstr(rs->getString("status"));
        }
    }, nullptr);

    auto *infoLabel = new QLabel(
        QString("<b>Type:</b> %1 &nbsp;|&nbsp; <b>Status:</b> %2 &nbsp;|&nbsp; <b>Occupancy:</b> %3 / %4 beds")
            .arg(roomType, status).arg(occupied).arg(capacity), &dlg);
    lay->addWidget(infoLabel);

    auto *occTitle = new QLabel("Current Bed Occupants:", &dlg);
    occTitle->setStyleSheet("font-weight:700; color:#94a3b8; font-size:10pt;");
    lay->addWidget(occTitle);

    auto *table = new QTableWidget(&dlg);
    table->setColumnCount(5);
    table->setHorizontalHeaderLabels({"Alloc ID", "Student Name", "USN", "Phone", "Allocated Date"});
    styleTable(table);
    table->setColumnHidden(0, true);
    lay->addWidget(table, 1);

    auto loadOccupants = [&]() {
        table->setRowCount(0);
        withDb([&](sql::Connection &c) {
            std::unique_ptr<sql::PreparedStatement> st(c.prepareStatement(
                "SELECT a.allocation_id, s.full_name, s.usn, s.phone, a.allocation_date "
                "FROM allocations a JOIN active_students s ON s.student_id=a.student_id "
                "WHERE a.room_id=? AND a.status='ACTIVE' ORDER BY a.allocation_date ASC"));
            st->setUInt64(1, roomId);
            std::unique_ptr<sql::ResultSet> rs(st->executeQuery());
            while (rs->next()) {
                int r = table->rowCount();
                table->insertRow(r);
                table->setItem(r, 0, new QTableWidgetItem(qstr(rs->getString("allocation_id"))));
                table->setItem(r, 1, new QTableWidgetItem(qstr(rs->getString("full_name"))));
                table->setItem(r, 2, new QTableWidgetItem(qstr(rs->getString("usn"))));
                table->setItem(r, 3, new QTableWidgetItem(qstr(rs->getString("phone"))));
                table->setItem(r, 4, new QTableWidgetItem(qstr(rs->getString("allocation_date"))));
            }
        }, nullptr);
    };
    loadOccupants();

    auto *btnRow = new QHBoxLayout;
    auto *allocBtn = new QPushButton("+ Allocate Bed to Student", &dlg);
    allocBtn->setObjectName("primaryAction");
    allocBtn->setCursor(Qt::PointingHandCursor);
    allocBtn->setEnabled(occupied < capacity && status.toUpper() != "MAINTENANCE");

    auto *vacateBtn = new QPushButton("Vacate Selected Bed", &dlg);
    vacateBtn->setObjectName("dangerAction");
    vacateBtn->setCursor(Qt::PointingHandCursor);

    auto *closeBtn = new QPushButton("Close", &dlg);
    closeBtn->setObjectName("ghostAction");
    connect(closeBtn, &QPushButton::clicked, &dlg, &QDialog::accept);

    btnRow->addWidget(allocBtn);
    btnRow->addWidget(vacateBtn);
    btnRow->addStretch(1);
    btnRow->addWidget(closeBtn);
    lay->addLayout(btnRow);

    connect(vacateBtn, &QPushButton::clicked, &dlg, [&]() {
        int r = table->currentRow();
        if (r < 0) {
            QMessageBox::information(&dlg, "Vacate", "Please select an occupant row first.");
            return;
        }
        QString allocId = table->item(r, 0)->text();
        QString sName = table->item(r, 1)->text();
        if (QMessageBox::question(&dlg, "Vacate Bed",
            QString("Are you sure you want to vacate %1 from Room %2?").arg(sName, roomNumber)) != QMessageBox::Yes) {
            return;
        }
        QString error;
        if (!withDb([&](sql::Connection &c) {
            Transaction tx(c);
            RoomOccupancy::vacate(c, allocId.toULongLong(), roomId, QDate::currentDate().toString(Qt::ISODate).toStdString());
            tx.commit();
        }, &error)) {
            QMessageBox::warning(&dlg, "Could not vacate room", error);
            return;
        }
        allocBtn->setEnabled(status.toUpper() != "MAINTENANCE");
        loadOccupants();
        loadRooms();
        loadAllocations();
        QMessageBox::information(&dlg, "Vacated", "Bed has been vacated.");
    });

    connect(allocBtn, &QPushButton::clicked, &dlg, [&]() {
        QDialog allocDlg(&dlg);
        allocDlg.setWindowTitle("Allocate Bed in Room " + roomNumber);
        allocDlg.resize(420, 200);
        auto *aLay = new QFormLayout(&allocDlg);
        auto *sCombo = new QComboBox(&allocDlg);
        withDb([&](sql::Connection &c) {
            std::unique_ptr<sql::Statement> st(c.createStatement());
            std::unique_ptr<sql::ResultSet> rs(st->executeQuery(
                "SELECT student_id, full_name, usn FROM active_students WHERE status='ACTIVE' "
                "AND student_id NOT IN (SELECT student_id FROM allocations WHERE status='ACTIVE') "
                "ORDER BY full_name"));
            while (rs->next()) {
                sCombo->addItem(qstr(rs->getString("full_name")) + " (" + qstr(rs->getString("usn")) + ")",
                                QVariant::fromValue<qulonglong>(rs->getUInt64("student_id")));
            }
        }, nullptr);

        if (sCombo->count() == 0) {
            QMessageBox::information(&dlg, "Allocate", "All active students currently have room allocations.");
            return;
        }

        auto *dateEdit = new QDateEdit(QDate::currentDate(), &allocDlg);
        dateEdit->setCalendarPopup(true);
        aLay->addRow("Select Student:", sCombo);
        aLay->addRow("Allocation Date:", dateEdit);

        auto *box = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &allocDlg);
        connect(box, &QDialogButtonBox::accepted, &allocDlg, &QDialog::accept);
        connect(box, &QDialogButtonBox::rejected, &allocDlg, &QDialog::reject);
        aLay->addRow(box);

        if (allocDlg.exec() == QDialog::Accepted) {
            uint64_t studentId = sCombo->currentData().toULongLong();
            QString error;
            if (!withDb([&](sql::Connection &c) {
                Transaction tx(c);
                RoomOccupancy::lockRoom(c, roomId, true);
                RoomOccupancy::requireUnallocatedStudent(c, studentId);
                std::unique_ptr<sql::PreparedStatement> ins(c.prepareStatement(
                    "INSERT INTO allocations(student_id, room_id, allocation_date, status) VALUES(?,?,?,'ACTIVE')"));
                ins->setUInt64(1, studentId);
                ins->setUInt64(2, roomId);
                ins->setString(3, utf8(dateEdit->date().toString("yyyy-MM-dd")));
                ins->executeUpdate();

                RoomOccupancy::recalculate(c, roomId);
                tx.commit();
            }, &error)) {
                QMessageBox::warning(&dlg, "Could not allocate bed", error);
                return;
            }
            loadOccupants();
            loadRooms();
            loadAllocations();
            QMessageBox::information(&dlg, "Allocated", "Bed allocated successfully!");
        }
    });

    dlg.exec();
}

// ============================================================
// MESS ATTENDANCE & DIETARY PREFERENCE TRACKER
// ============================================================
void StarterWindow::showDietaryAndAttendanceDialog() {
    if (!requireStaffOrAdmin("view dietary and attendance information")) return;

    QDialog dlg(this);
    dlg.setWindowTitle("Mess Attendance & Dietary Preference Tracker");
    dlg.resize(720, 520);

    auto *mainLay = new QVBoxLayout(&dlg);
    mainLay->setContentsMargins(20, 16, 20, 16);
    mainLay->setSpacing(12);

    auto *title = new QLabel("🍽️ Dietary Preferences & Daily Mess Attendance", &dlg);
    title->setStyleSheet(QString("font-size:14pt; font-weight:800; color:%1;").arg(g_isDarkMode ? "#f8fafc" : "#0f172a"));
    auto *sub = new QLabel("Track resident dietary requirements and kitchen headcount.", &dlg);
    sub->setStyleSheet(QString("color:%1; font-size:9pt;").arg(g_isDarkMode ? "#94a3b8" : "#475569"));
    mainLay->addWidget(title);
    mainLay->addWidget(sub);

    int totalStudents = 0;
    int totalOccupied = 0;
    int vegCount = 0;
    int nonVegCount = 0;
    int unspecifiedCount = 0;
    bool hasDietaryColumn = false;
    QString countsError;
    const bool countsLoaded = withDb([&](sql::Connection &c) {
        std::unique_ptr<sql::PreparedStatement> columnCheck(c.prepareStatement(
            "SELECT COUNT(*) AS column_count FROM INFORMATION_SCHEMA.COLUMNS "
            "WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'students' "
            "AND COLUMN_NAME = 'dietary_preference'"));
        std::unique_ptr<sql::ResultSet> columnRow(columnCheck->executeQuery());
        if (columnRow->next())
            hasDietaryColumn = columnRow->getInt("column_count") > 0;

        std::unique_ptr<sql::Statement> studentQuery(c.createStatement());
        std::unique_ptr<sql::ResultSet> studentRow(studentQuery->executeQuery(
            "SELECT COUNT(*) AS total_students FROM active_students WHERE status = 'ACTIVE'"));
        if (studentRow->next())
            totalStudents = studentRow->getInt("total_students");

        std::unique_ptr<sql::Statement> occupancyQuery(c.createStatement());
        std::unique_ptr<sql::ResultSet> occupancyRow(occupancyQuery->executeQuery(
            "SELECT COALESCE(SUM(occupied_beds), 0) AS occupied_beds "
            "FROM rooms WHERE is_active = TRUE"));
        if (occupancyRow->next())
            totalOccupied = occupancyRow->getInt("occupied_beds");

        if (hasDietaryColumn) {
            std::unique_ptr<sql::Statement> dietQuery(c.createStatement());
            std::unique_ptr<sql::ResultSet> dietRow(dietQuery->executeQuery(
                "SELECT "
                "COUNT(DISTINCT CASE WHEN s.dietary_preference = 'VEGETARIAN' "
                "THEN s.student_id END) AS vegetarian_count, "
                "COUNT(DISTINCT CASE WHEN s.dietary_preference = 'NON_VEGETARIAN' "
                "THEN s.student_id END) AS non_vegetarian_count, "
                "COUNT(DISTINCT CASE WHEN s.dietary_preference = 'UNSPECIFIED' "
                "THEN s.student_id END) AS unspecified_count "
                "FROM active_students s WHERE s.status = 'ACTIVE'"));
            if (dietRow->next()) {
                vegCount = dietRow->getInt("vegetarian_count");
                nonVegCount = dietRow->getInt("non_vegetarian_count");
                unspecifiedCount = dietRow->getInt("unspecified_count");
            }
        }
    }, &countsError);
    if (!countsLoaded) {
        QMessageBox::critical(&dlg, "Could not load mess counts", countsError);
        return;
    }

    auto *dietGrid = new QGridLayout;
    dietGrid->setSpacing(10);

    QSettings settings("HostelOS", "MessDietary");
    auto makeCard = [&](int col, const QString &icon, const QString &titleStr, int count, const QString &color) {
        auto *card = new QFrame(&dlg);
        card->setStyleSheet("QFrame{background:#1e293b; border-radius:10px; border:1px solid #334155; padding:12px;}");
        auto *l = new QVBoxLayout(card);
        l->setSpacing(4);
        auto *cap = new QLabel(icon + " " + titleStr, card);
        cap->setStyleSheet("color:#94a3b8; font-size:8.5pt; font-weight:700;");
        auto *val = new QLabel(QString::number(count), card);
        val->setStyleSheet(QString("color:%1; font-size:22pt; font-weight:800;").arg(color));
        l->addWidget(cap);
        l->addWidget(val);
        dietGrid->addWidget(card, 0, col);
    };

    makeCard(0, "👥", "ACTIVE STUDENTS", totalStudents, "#60a5fa");
    makeCard(1, "🥗", "VEGETARIAN", vegCount, "#10b981");
    makeCard(2, "🍗", "NON-VEGETARIAN", nonVegCount, "#f59e0b");
    mainLay->addLayout(dietGrid);

    auto *dietStatus = new QLabel(&dlg);
    dietStatus->setWordWrap(true);
    if (!hasDietaryColumn) {
        dietStatus->setText(
            "Dietary tracking needs a database update. Run "
            "database/migrations/2026_10_27_student_dietary_preference.sql.");
    } else if (totalStudents == 0) {
        dietStatus->setText("No active students are recorded.");
    } else if (unspecifiedCount > 0) {
        dietStatus->setText(QString("%1 of %2 active students still need a dietary preference. "
                                    "Set it in Students Directory > Edit student.")
                                .arg(unspecifiedCount).arg(totalStudents));
    } else {
        dietStatus->setText(QString("Dietary preferences are recorded for all %1 active students.")
                                .arg(totalStudents));
    }
    dietStatus->setStyleSheet(QString("color:%1; font-size:9pt;")
        .arg(g_isDarkMode ? "#fbbf24" : "#92400e"));
    mainLay->addWidget(dietStatus);

    auto *mealBox = new QGroupBox(QString("Today's Headcount — %1").arg(QDate::currentDate().toString("dd MMM yyyy")), &dlg);
    mealBox->setStyleSheet("font-weight:700; font-size:10pt;");
    auto *boxLay = new QGridLayout(mealBox);
    boxLay->setSpacing(10);

    const QString todayKey = QDate::currentDate().toString("yyyy-MM-dd");
    auto makeMealSpinner = [&](int col, const QString &name, int defaultVal) -> QSpinBox* {
        auto *lbl = new QLabel(name, mealBox);
        lbl->setStyleSheet("font-size:9pt; font-weight:600;");
        auto *sp = new QSpinBox(mealBox);
        sp->setRange(0, 2000);
        int saved = settings.value(QString("%1/%2").arg(todayKey, name), defaultVal).toInt();
        sp->setValue(saved);
        boxLay->addWidget(lbl, 0, col);
        boxLay->addWidget(sp, 1, col);
        return sp;
    };

    auto *bSpin = makeMealSpinner(0, "Breakfast", totalOccupied > 0 ? (totalOccupied * 85 / 100) : 0);
    auto *lSpin = makeMealSpinner(1, "Lunch", totalOccupied > 0 ? (totalOccupied * 95 / 100) : 0);
    auto *sSpin = makeMealSpinner(2, "Snacks", totalOccupied > 0 ? (totalOccupied * 75 / 100) : 0);
    auto *dSpin = makeMealSpinner(3, "Dinner", totalOccupied > 0 ? (totalOccupied * 90 / 100) : 0);

    mainLay->addWidget(mealBox);

    auto *btnRow = new QHBoxLayout;
    auto *saveBtn = new QPushButton("Save Headcount", &dlg);
    saveBtn->setObjectName("primaryAction");
    saveBtn->setCursor(Qt::PointingHandCursor);

    auto *exportBtn = new QPushButton("Export Kitchen Summary", &dlg);
    exportBtn->setObjectName("secondaryAction");
    exportBtn->setCursor(Qt::PointingHandCursor);

    auto *closeBtn = new QPushButton("Close", &dlg);
    closeBtn->setObjectName("ghostAction");
    connect(closeBtn, &QPushButton::clicked, &dlg, &QDialog::accept);

    btnRow->addWidget(saveBtn);
    btnRow->addWidget(exportBtn);
    btnRow->addStretch(1);
    btnRow->addWidget(closeBtn);
    mainLay->addLayout(btnRow);

    connect(saveBtn, &QPushButton::clicked, &dlg, [&]() {
        settings.setValue(QString("%1/Breakfast").arg(todayKey), bSpin->value());
        settings.setValue(QString("%1/Lunch").arg(todayKey), lSpin->value());
        settings.setValue(QString("%1/Snacks").arg(todayKey), sSpin->value());
        settings.setValue(QString("%1/Dinner").arg(todayKey), dSpin->value());
        settings.sync();
        QMessageBox::information(&dlg, "Saved", "Kitchen headcount saved successfully!");
    });

    connect(exportBtn, &QPushButton::clicked, &dlg, [&]() {
        QString html = QString(
            "<!doctype html><html><head><meta charset='utf-8'><title>Hostel Kitchen Daily Summary</title>"
            "<style>body{font-family:Arial,sans-serif;padding:32px;color:#1e293b;max-width:700px;margin:auto}"
            "h1{color:#1e40af;text-align:center}table{width:100%;border-collapse:collapse;margin:20px 0}"
            "th,td{border:1px solid #cbd5e1;padding:12px;text-align:left}th{background:#f1f5f9}</style></head><body>"
            "<h1>🍽️ Hostel Kitchen Meal & Headcount Report</h1>"
            "<p><b>Date:</b> %1 &nbsp;|&nbsp; <b>Active Students:</b> %2</p>"
            "<table><tr><th>Diet Category</th><th>Boarders</th></tr>"
            "<tr><td>Vegetarian</td><td>%3</td></tr>"
            "<tr><td>Non-Vegetarian</td><td>%4</td></tr>"
            "<tr><td>Not recorded</td><td>%5</td></tr></table>"
            "<table><tr><th>Meal</th><th>Expected Headcount</th></tr>"
            "<tr><td>Breakfast</td><td>%6</td></tr><tr><td>Lunch</td><td>%7</td></tr>"
            "<tr><td>Snacks</td><td>%8</td></tr><tr><td>Dinner</td><td>%9</td></tr></table>"
            "</body></html>")
            .arg(QDate::currentDate().toString("dd MMMM yyyy"))
            .arg(totalStudents).arg(vegCount).arg(nonVegCount).arg(unspecifiedCount)
            .arg(bSpin->value()).arg(lSpin->value()).arg(sSpin->value()).arg(dSpin->value());

        saveDocument(&dlg, "Kitchen Summary", "Kitchen-Summary-" + todayKey, html);
    });

    dlg.exec();
}

// ============================================================
// STUDENT PHOTO & AVATAR MANAGER
// ============================================================
void StarterWindow::manageStudentPhoto() {
    if (!requireStaffOrAdmin("view or update student photos")) return;

    if (!studentsTable_ || studentsTable_->currentRow() < 0) {
        QMessageBox::information(this, "Student Photo", "Please select a student row first.");
        return;
    }
    const int row = studentsTable_->currentRow();
    const QString studentId = studentsTable_->item(row, 0) ? studentsTable_->item(row, 0)->text() : QString();
    const QString studentName = studentsTable_->item(row, 1) ? studentsTable_->item(row, 1)->text() : QString();
    const QString usn = studentsTable_->item(row, 2) ? studentsTable_->item(row, 2)->text() : QString();

    QDir().mkpath("avatars");
    const QString photoPath = QString("avatars/student_%1.png").arg(studentId);

    QDialog dlg(this);
    dlg.setWindowTitle(QString("Student Photo — %1 (%2)").arg(studentName, usn));
    dlg.resize(380, 420);
    auto *lay = new QVBoxLayout(&dlg);
    lay->setSpacing(12);

    auto *photoPreview = new QLabel(&dlg);
    photoPreview->setFixedSize(180, 180);
    photoPreview->setAlignment(Qt::AlignCenter);

    auto refreshPreview = [&]() {
        const QPixmap source(photoPath);
        if (!source.isNull()) {
            constexpr int previewSize = 180;
            const QPixmap scaled = source.scaled(previewSize, previewSize,
                                                  Qt::KeepAspectRatioByExpanding,
                                                  Qt::SmoothTransformation);
            const QRect crop((scaled.width() - previewSize) / 2,
                             (scaled.height() - previewSize) / 2,
                             previewSize, previewSize);
            QPixmap circular(previewSize, previewSize);
            circular.fill(Qt::transparent);
            QPainter painter(&circular);
            painter.setRenderHint(QPainter::Antialiasing, true);
            QPainterPath circle;
            circle.addEllipse(QRectF(1.5, 1.5, previewSize - 3.0, previewSize - 3.0));
            painter.setClipPath(circle);
            painter.drawPixmap(QRect(0, 0, previewSize, previewSize), scaled, crop);
            painter.setClipping(false);
            painter.setPen(QPen(QColor("#3b82f6"), 3));
            painter.setBrush(Qt::NoBrush);
            painter.drawEllipse(QRectF(1.5, 1.5, previewSize - 3.0, previewSize - 3.0));
            photoPreview->setPixmap(circular);
            photoPreview->setStyleSheet("background:transparent; border:none;");
        } else {
            photoPreview->setPixmap(QPixmap());
            const QString initials = studentName.left(1).toUpper();
            photoPreview->setText(QString("<span style='font-size:36pt; font-weight:800; color:#60a5fa;'>%1</span>").arg(initials));
            photoPreview->setStyleSheet("border: 2px dashed #475569; border-radius: 90px; background: #1e293b;");
        }
    };
    refreshPreview();

    lay->addWidget(photoPreview, 0, Qt::AlignCenter);

    auto *infoLbl = new QLabel(QString("<b>%1</b><br><span style='color:#94a3b8;'>USN: %2</span>").arg(studentName, usn), &dlg);
    infoLbl->setAlignment(Qt::AlignCenter);
    lay->addWidget(infoLbl);

    auto *uploadBtn = new QPushButton("📷  Upload / Change Photo", &dlg);
    uploadBtn->setObjectName("primaryAction");
    uploadBtn->setCursor(Qt::PointingHandCursor);

    auto *deleteBtn = new QPushButton("🗑️  Remove Photo", &dlg);
    deleteBtn->setObjectName("dangerAction");
    deleteBtn->setCursor(Qt::PointingHandCursor);

    auto *closeBtn = new QPushButton("Close", &dlg);
    closeBtn->setObjectName("ghostAction");
    closeBtn->setCursor(Qt::PointingHandCursor);

    connect(uploadBtn, &QPushButton::clicked, &dlg, [&]() {
        const QString file = QFileDialog::getOpenFileName(
            &dlg, "Choose Student Photo", QString(), "Image files (*.png *.jpg *.jpeg *.bmp)");
        if (file.isEmpty()) return;
        QPixmap pix(file);
        if (pix.isNull()) {
            QMessageBox::warning(&dlg, "Photo", "Could not load selected image.");
            return;
        }
        const QPixmap normalized = pix.scaled(800, 800, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        if (!normalized.save(photoPath, "PNG")) {
            QMessageBox::warning(&dlg, "Photo", "Could not save the selected photo.");
            return;
        }
        refreshPreview();
        QMessageBox::information(&dlg, "Photo", "Student photo updated successfully!");
    });

    connect(deleteBtn, &QPushButton::clicked, &dlg, [&]() {
        if (QFile::exists(photoPath)) {
            QFile::remove(photoPath);
            refreshPreview();
            QMessageBox::information(&dlg, "Photo", "Photo removed.");
        }
    });

    connect(closeBtn, &QPushButton::clicked, &dlg, &QDialog::accept);

    lay->addWidget(uploadBtn);
    lay->addWidget(deleteBtn);
    lay->addWidget(closeBtn);
    dlg.exec();
}

