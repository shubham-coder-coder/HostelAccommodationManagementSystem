# Master Upgrade Checklist — Hostel Accommodation Management System

This is the consolidated acceptance checklist for the complete project. It distinguishes code that is present from work that still requires implementation or verification. **Do not treat an unchecked item as complete just because related code exists.**

## 1. Security and authentication
- [ ] Complete Admin, Teacher/Warden, and Student role-based access control (RBAC).
- [ ] Secure every screen, button, service, and database operation.
- [ ] Remove or migrate legacy UI code that executes direct SQL.
- [ ] Audit prepared statements throughout all database operations.
- [ ] Verify salted password hashing, password changes, and legacy-hash handling.
- [ ] Secure login sessions, logout, and unauthorized access handling.
- [ ] Restrict students to their own personal, payment, attendance, and academic records.
- [ ] Run negative authorization tests for each role and each mutation.

## 2. Background database processing
- [x] Add a reusable Qt Concurrent database task helper that creates a connection inside the worker and returns results to the QObject context thread.
- [ ] Migrate every slow database read/write in the active UI to background tasks.
- [ ] Handle cancellation, timeouts, errors, and task cleanup safely.
- [ ] Prevent duplicate submissions and unsafe concurrent updates.
- [ ] Add progress/status feedback and verify that the interface remains responsive.

## 3. Database management and recovery
- [ ] Verify the complete MySQL schema and foreign-key relationships against the actual target database.
- [ ] Create safe, versioned database migrations.
- [ ] Resolve schema inconsistencies without deleting existing data.
- [ ] Add transaction and rollback handling to multi-step operations.
- [ ] Verify database backup and restore end to end.
- [ ] Test recovery, connection failures, and incomplete/corrupt backups on a disposable database.
- [ ] Keep credentials out of source code and use secure local configuration.

## 4. Hostel management workflows
- [ ] Verify student registration, editing, search, and status management.
- [ ] Verify room management and real-time availability checks.
- [ ] Validate room allocation, transfer, and vacating workflows.
- [ ] Verify payment recording, history, receipts, and outstanding balance calculations.
- [ ] Verify complaint submission and staff resolution.
- [ ] Verify visitor registration, check-in, and check-out.
- [ ] Verify leave application, approval, and rejection.
- [ ] Verify attendance records and reporting.
- [ ] Validate grade calculations, GPA/CGPA, and academic records.
- [ ] Add missing validation, duplicate prevention, and audit logs.

## 5. Reports and notifications
- [ ] Verify PDF and CSV exports with real test data.
- [ ] Complete occupancy, payment, attendance, and academic reports.
- [ ] Verify dashboard statistics and analytics against database values.
- [ ] Implement and test email notifications with secure SMTP configuration.
- [ ] Add optional scheduled reports and reminders.
- [ ] Ensure all reports respect role permissions and data privacy.

## 6. UI layout, screen fitting, and usability
- [x] Lower the main-window minimum size to support smaller laptop windows.
- [x] Make table columns user-resizable and prevent long values from forcing the whole table wider.
- [x] Enable scrollbars and per-pixel scrolling for data tables.
- [ ] Test every page and dialog at 1366x768, 1920x1080, and smaller window sizes.
- [ ] Test Windows scaling at 100%, 125%, and 150%.
- [ ] Fix any remaining clipped controls, overlap, excessive whitespace, and navigation misalignment found in visual testing.
- [ ] Ensure all forms and dialogs resize correctly and can be used with keyboard navigation.
- [ ] Standardize fonts, colors, spacing, loading states, errors, and empty states across every page.

## 7. Automated testing and quality assurance
- [ ] Add/complete unit tests for models, services, authentication, authorization, and calculations.
- [ ] Add integration tests for MySQL and transactions.
- [ ] Run RBAC tests for Admin, Teacher/Warden, and Student.
- [ ] Test end-to-end workflows from login through completion.
- [ ] Test invalid inputs, database failures, and concurrent operations.
- [ ] Build successfully in both Debug and Release configurations on Windows with the intended Qt/MSVC/Connector versions.
- [ ] Fix compiler warnings, runtime errors, and regressions.
- [ ] Verify every major feature against a disposable test database.

## 8. Build, installer, and deployment
- [ ] Finalize CMake configuration and dependency discovery.
- [ ] Verify Qt and MySQL Connector/C++ versions and runtime libraries.
- [ ] Finalize CMake presets and packaging.
- [ ] Create a Windows installer with required runtime dependencies.
- [ ] Test installation, launch, configuration, upgrade, and uninstallation on a clean Windows machine.
- [ ] Document setup, database initialization, backup, restore, and troubleshooting.
- [ ] Produce a final integrated source ZIP and a separately verified installer.

## Current package notes

- The project includes a reusable `DatabaseTask.h` Qt Concurrent helper, but the helper's presence does not mean every active UI database call has been migrated.
- The main UI has initial responsive table/window improvements, but full screen-size and DPI testing remains required.
- The active `StarterWindow` still contains direct SQL code paths. A full role-by-role review and migration is required before claiming complete RBAC coverage.
- This source package intentionally excludes local credentials, Qt Creator user settings, build directories, and compiled binaries. Configure a local `config/database.ini` from `config/database.example.ini` and build with the required Qt and MySQL Connector/C++ toolchain.
- No destructive database migration is run by this package. Back up any real database before testing migrations or restore functions.
