# Roadmap implementation and verification status

This document distinguishes source-level changes from checks that require the target Windows machine.

## Implemented in the current source tree

- CMake explicitly lists all current C++ source and header files.
- The allocation path uses a transaction, locks the selected room/student rows, checks for an existing active allocation, and refuses a room with no free capacity.
- The allocation guard now also rejects rooms whose status is `MAINTENANCE` even if a stale form still shows that room.
- Vacating a bed preserves a room's `MAINTENANCE` status instead of incorrectly changing it to `AVAILABLE`.
- Room edits reject a capacity lower than the displayed occupied-bed count.
- CSV export now omits hidden/internal columns and rows hidden by the current live search, so the exported file reflects the visible filtered view.
- CSV cells are quoted and spreadsheet formula prefixes are neutralized.
- The database inspection SQL uses metadata queries and does not modify tables.
- Backup/restore scripts and preflight documentation are included.

## Not yet verified here

- A Windows build with Qt 6.12 MSVC 2022 and the user's exact MySQL Connector/C++ 26.7 installation.
- Live queries against the user's `hostel_accommodation_db` schema.
- End-to-end CRUD tests for all modules.
- Correct outstanding-fee calculations and printable receipts; the actual fee schedule and due-period rules must be confirmed before totals can be authoritative. Payment summary subtotals now recognize both `COMPLETED`/`PAID` and `PENDING`/`UNPAID` labels.
- Admin/staff login, password hashing, and role-based permissions. These must be integrated and tested before the application can be described as having secure authentication.

## Safe verification order

1. Back up the database and copy the project to a new folder.
2. Run `tools/Verify-Project.ps1` and `tools/Check-BuildEnvironment.ps1`.
3. Open `CMakeLists.txt` in Qt Creator and build with the target kit.
4. Run the read-only database inspection script and compare actual table/column names to `docs/feature_tables.md`.
5. Test CRUD and allocation flows against a non-production database copy.
6. Only after the previous checks pass, test payments/reports against agreed fee and due-date rules.


## Latest incremental upgrade
- Added `database/preflight_schema_readonly.sql` and `docs/DATABASE_PREFLIGHT_UPGRADE.md` to help compare the live schema with the application expectations without modifying tables or data.
- This is an inspection aid, not a schema migration and not evidence of a successful live connection.

## Upgrade 2 — Database compatibility and reliability

Added a generic, read-only `database/database_compatibility_preflight_readonly.sql` that inventories the selected schema, columns, foreign keys, and indexes. See `docs/DATABASE_COMPATIBILITY_AND_RELIABILITY_UPGRADE.md` for a safe review workflow. This is a diagnostic foundation, not proof that the live database is compatible; runtime checks and schema-specific fixes remain pending.

## Upgrade 21 — Reports and data export review
- Added `docs/REPORTS_EXPORT_UPGRADE.md` documenting the existing report dashboard, CSV exports, interpretation limits, and release checks.
- Added `docs/REPORTS_EXPORT_RELEASE_TESTS.csv` with report, CSV-safety, permissions, backup, and recovery validation cases.
- This is a validation/documentation upgrade. It does not certify the existing report queries against the live schema or change the fee-calculation rules.


## UI reference integration
Upgrade 23 applies a native Qt Widgets dark enterprise layout inspired by the supplied HostelOS Pro HTML mockup. See `HOSTELOS_HTML_DESIGN_UPGRADE.md`.

## Enterprise Upgrades Completed — October 2026

1. **Visitor Management**: Full visitor registration, check-in, relationship/student linking, purpose tracking, and checkout logging.
2. **Visual Analytics & Charts**:
   - `OccupancyDonutWidget`: Interactive occupancy rate donut chart with available, occupied, and maintenance segments.
   - `RevenueBarWidget`: Fee collection overview comparing paid vs pending fees with live currency formatting.
   - `ComplaintDonutWidget`: Complaint resolution status breakdown (Resolved vs In Progress vs Submitted/Open).
3. **Professional Vector PDF & Printable Documents**:
   - One-click direct PDF generation using Qt's `QPdfWriter` with A4 page layout and 300 DPI resolution.
   - Official Student Gate Pass with embedded photo avatar, emergency guardian contacts, room allocation info, and authority signature blocks.
   - Student No-Dues Clearance Certificate with real-time fee balance check.
   - Formal Payment Transaction Receipt with payment method, status, and bank reference.
4. **Interactive Bed & Floor Plan Matrix**:
   - Visual grid of room cards with color-coded bed occupancy slots (Available, Full, Maintenance).
   - "View & Allocate" Room Inspector modal displaying current occupants, allocation dates, and direct bed allocation/vacate buttons.
5. **Mess & Dining Management Suite**:
   - 7-Day Weekly Mess Menu Planner with sample preset, local persistence, and menu export.
   - Dietary Preferences & Daily Attendance Tracker calculating Vegetarian vs Non-Vegetarian resident split and today's meal headcount (Breakfast, Lunch, Snacks, Dinner) with exportable kitchen summary report.
6. **Bulk Student CSV Onboarding**:
   - CSV spreadsheet importer with header validation, duplicate USN detection, and batch insertion.
7. **Database Backup & In-App Restore Utility**:
   - 1-Click Database Backup exporting complete SQL schema and rows.
   - In-App 1-Click Database Restore executing SQL backups inside a transaction with foreign key safety toggling.
8. **Automated Alerts & Action Center**:
   - Real-time top bar alert pill displaying badge counter for critical items.
   - Action Center dialog covering Overdue Leaves, High/Urgent Unresolved Complaints, and Pending Fee Dues with quick navigation buttons.
9. **Student Photo & Avatar Management**:
   - Student photo uploader with local asset storage (`avatars/student_<id>.png`), avatar preview, initials fallback, and base64 embedding in printable documents.

## Core Architecture & Security Consolidation Completed
- **CTest Suite**: Offline PBKDF2 PasswordHasher test suite configured in `CMakeLists.txt` (`hostel_password_hasher_tests`).
- **SQL Hygiene**: Conflicting legacy SQL and destructive clean rebuild scripts removed from `database/` root and safely stored in `database/legacy/*.disabled`.
- **Schema & Migration Alignment**: Baseline `database/schema.sql` synchronized with canonical `app_users`, `app_login_audit`, `app_user_audit_log`, and `payment_audit_log`. Safe idempotent migration script `database/migrate_users_to_app_users_safe.sql` provided.
- **Repository Reconciliation**: `UserRepository` queries `app_users` first with legacy `users` fallback; `Types.h` supports both `STAFF` and `WARDEN`.
- **Preflight Validation**: `config/database.example.ini` sanitized; `Verify-Project.ps1` completes with 0 errors and 0 warnings.

## Revision v4 additions
- Read-only Qt `AttendanceTableModel` adapter added as a model/view foundation, with regression tests.
- Current-view CSV export now uses `QSaveFile` atomic commit semantics and retains spreadsheet-formula injection protection.
- `DatabaseManager::connection()` now rejects access from a thread other than the thread that opened the connection.
- No connection pool or background database worker is claimed; see `REMAINING_UPGRADES_V4.md` for the required per-thread contract and remaining integration work.
