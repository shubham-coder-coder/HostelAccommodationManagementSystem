# Hostel Accommodation Management System

Integrated Qt 6 / C++17 / MySQL desktop project. This ZIP is a single project folder; extract it to a new folder and open its `CMakeLists.txt` in Qt Creator. Do not merge individual module ZIPs into another folder.

## Modules in this build

- **Students:** list, search, add, edit, delete, refresh.
- **Rooms:** list, add, edit, delete, refresh; occupancy-aware capacity checks.
- **Room allocation:** allocate active students to available capacity, prevent duplicate active allocations, vacate allocation and update occupancy in a transaction.
- **Payments:** record and view payments, transaction-reference duplicate check.
- **Complaints:** submit complaint, set priority, update status and resolution comment.
- **Visitors:** register/check in a visitor, associate the visit with a student, check out visitors.
- **Leave requests:** apply for leave and approve/reject pending requests.
- **Connection diagnostics:** test MySQL connection and show database errors in the status area.
- **Current-tab CSV export:** export the selected Students, Rooms, Allocation, Complaint, Visitor, Leave, Payment, or Reports table with quoted UTF-8 CSV fields.

The visitor, complaint and leave tabs expect the corresponding tables to already exist. Missing tables are reported in the status area; the app does not create or alter tables automatically.

## Build on Windows

1. Keep your current working folder and database as a backup.
2. Extract this ZIP to a **new** folder.
3. In Qt Creator, open this folder's `CMakeLists.txt` and select your **Qt 6.12 MSVC 2022 64-bit** kit.
4. Ensure MySQL Connector/C++ is installed and CMake can locate its `mysql-concpp` package. If necessary, set `MYSQL_CONCPP_DIR` to the directory containing `mysql-concpp-config.cmake`.
5. Copy `config/database.example.ini` to `config/database.ini`. Enter your own host, port, database, username and password in the local file. Do not share it or commit it.
6. Configure/build in Qt Creator, then run the application. The build copies the selected INI file beside the executable under `config/database.ini`.
7. Use **Test MySQL connection** before changing records.

## Database compatibility and safety

This app targets the database layout used by the project code: `students.full_name`, `rooms.monthly_fee`, allocation records with `status`, and payment records with a `notes` column. Complaints, visitor logging and leave management use the column names in `docs/feature_tables.md`. Your live database may differ; if a tab reports a missing column/table, stop and compare the live schema before changing anything. No schema-rebuild or repair script is run by the app, and this ZIP intentionally excludes destructive database scripts.

## Verification status

The source package and ZIP structure were checked in this environment. It was **not possible to compile or run the Windows Qt/MSVC/MySQL Connector build here**, and live-database compatibility has not been tested. Please treat the first run as a test: back up your database and verify each module against a non-production copy before relying on it for real hostel records.


## New upgrade: reports and CSV export

The Reports tab adds read-only summary metrics for students, active rooms and bed occupancy, payment totals, leave requests, complaints, and visitor entries. Use **Refresh reports** to query the database and **Export report to CSV** to save the currently displayed metrics. This feature does not create, alter, or drop database tables. Optional-table/schema differences may cause a report query to fail; verify against a database backup before relying on totals.

## Build status

This archive was checked for ZIP integrity. It has not been compiled with the target Windows Qt/MSVC/MySQL toolchain in this environment. Use the included verification checklist before treating it as production-ready.


## Upgrade: export any module table

Use **Export current tab to CSV** in the top bar to export the table currently displayed in any module. The export includes only visible columns and rows (so hidden internal IDs and rows filtered out by search are excluded), escapes quotes and commas according to CSV rules, neutralizes common spreadsheet formula prefixes, and writes UTF-8 with a BOM for spreadsheet compatibility. It exports the currently loaded view; click that module’s Refresh button first if you need current database values.

## Build/integration repair upgrade

- CMake now checks for common MySQL Connector/C++ JDBC package targets and reports a clearer configuration error if none is exported.
- `tools/Check-BuildEnvironment.ps1` checks project file presence and CMake availability without showing credentials.
- `database/inspect_schema_readonly.sql` inspects the selected database's table/column/foreign-key layout using read-only metadata queries.
- See `docs/BUILD_INTEGRATION_REPAIR.md` for the recommended build and verification sequence.

These changes improve diagnosis but do not substitute for compiling with the exact Windows toolchain. A successful build and a live database test are still required.

## Latest upgrade: safer CSV exports

Both CSV export actions now escape quoted fields and neutralize common spreadsheet formula prefixes in exported values. See `docs/CSV_EXPORT_SAFETY_UPGRADE.md` for details and manual verification steps. This source change does not alter the database.


## Database backup and restore

Before testing upgrades, see `docs/DATABASE_BACKUP_RESTORE.md`. The backup helper is intended to be non-destructive; restore is destructive and requires explicit confirmation.

## Preflight verification upgrade

Run `powershell -NoProfile -ExecutionPolicy Bypass -File .\tools\Verify-Project.ps1` to check that required files and CMake-referenced source/header paths exist. This check is read-only and does not build the application or connect to MySQL. See `docs/PREFLIGHT_AND_TESTING.md` for the Windows build and safe test sequence.


## Latest upgrade: student input validation
See `docs/INPUT_VALIDATION_UPGRADE.md` for the new phone and optional email validation and manual test steps.


## Latest upgrade
- Rooms tab live search by room number, block, floor, type, occupancy, fee, and status. See `docs/ROOM_SEARCH_UPGRADE.md` for manual verification.


### Latest UI enhancement: Room Allocation Search
The Room Allocation tab has a live search field for student, USN, room, block, dates, status, and notes. See `docs/ALLOCATION_SEARCH_UPGRADE.md`.


### Payment search upgrade
The Payments tab includes live search across student identity, amount, date, payment method/type/status, transaction reference, and remarks. See `docs/PAYMENT_SEARCH_UPGRADE.md`.


## Complaint search upgrade

The Complaints tab includes a case-insensitive live search across student, USN, room, category, description, priority, status, date, and resolution. See `docs/COMPLAINT_SEARCH_UPGRADE.md` for manual verification steps.


## Visitor search upgrade
The Visitors tab has a live case-insensitive search across visitor identity, contact, linked student, visit purpose, timestamps, and status. See `docs/VISITOR_SEARCH_UPGRADE.md`.

The Leave Requests tab also supports live case-insensitive search by student, USN, dates, reason, status, and review comment. See `docs/LEAVE_REQUEST_SEARCH_UPGRADE.md`.

### Room occupancy percentage
The Rooms tab includes a calculated Occupancy % column (`occupied_beds / capacity * 100`). It is display-only and requires no database migration. See `docs/ROOM_OCCUPANCY_PERCENTAGE_UPGRADE.md` for manual checks.


### Room occupancy visual indicators

The Rooms tab uses green/yellow/red backgrounds in the Occupancy % column for empty, partially occupied, and full rooms. Hover for occupied-bed details. See `docs/ROOM_OCCUPANCY_COLORS.md`.


## Table row copy
Right-click a populated row in any data table and choose **Copy selected row** to copy its visible values as tab-separated text. Hidden internal ID columns are excluded. See `docs/TABLE_ROW_COPY_UPGRADE.md`.


## Keyboard search shortcut
Press **Ctrl+F** to focus and select the search query on the current searchable tab. See `docs/KEYBOARD_SEARCH_SHORTCUT_UPGRADE.md`.


## Keyboard refresh shortcut upgrade

- Press **Ctrl+R** to refresh the currently selected data tab (Students, Rooms, Room Allocation, Complaints, Visitors, Leave Requests, Payments, or Reports).
- Press **Ctrl+F** to focus the active tab's search field when that tab has one.
- Refresh reloads data from the configured MySQL database; it does not alter the database schema.

### CSV export shortcut
Press **Ctrl+E** to export the current data table to CSV using the existing export dialog. See `docs/EXPORT_SHORTCUT_UPGRADE.md`.


## Roadmap status

See `docs/ROADMAP_IMPLEMENTATION_STATUS.md` for the implemented source-level safety fixes and the remaining build, database, fee-rule, and authentication verification work. This project must not be treated as production-verified until the Windows build and live database tests pass.


## Latest roadmap pass: payment report status compatibility

Payment summary totals now recognize both current (`COMPLETED`/`PENDING`) and legacy (`PAID`/`UNPAID`) status labels. See `docs/PAYMENT_REPORT_STATUS_FIX.md`. Full fee balances and receipt generation remain pending because billing rules must be specified first.


## Database preflight (read-only)
See `docs/DATABASE_PREFLIGHT_UPGRADE.md` and run `database/preflight_schema_readonly.sql` against the intended schema before making schema changes. It only reads metadata and row counts; it does not repair the database.


## Read-only integrity diagnostics
See `docs/DATABASE_INTEGRITY_DIAGNOSTICS.md` and `database/integrity_diagnostics_readonly.sql` to identify allocation/occupancy inconsistencies before making repairs. The script does not change data.


## Credential safety
Read `docs/DATABASE_CREDENTIAL_SAFETY.md` before configuring MySQL. Keep your private `config/database.ini` out of shared ZIPs and screenshots.


## CRUD and integration verification
Use `docs/CRUD_INTEGRATION_TEST_CHECKLIST.md` to test each module against your own MySQL instance. The checklist is a test plan, not a claim that the listed operations are all implemented or already passed.


## Payment reconciliation
See `docs/PAYMENT_RECONCILIATION_READONLY.md` and `database/payment_reconciliation_readonly.sql` to compare payment records by student, status, type, and month. This is a read-only reconciliation report; it is not an invoice ledger or an outstanding-fee calculator.


## Printable payment record
Select a payment and use **Export selected receipt (HTML)** to create a printable record. See `docs/PAYMENT_RECEIPT_EXPORT_UPGRADE.md` for limitations and test steps. This is not a tax invoice or a fee-balance ledger.


## Payment status update
The Payments tab includes **Update selected status** for correcting a payment status after verification. See `docs/PAYMENT_STATUS_UPDATE_UPGRADE.md`. Role-based authorization and an immutable audit trail are not yet implemented.


## Login/role schema foundation
An additive schema for future login and role enforcement is in `database/auth_users_foundation_additive.sql`. It creates no default account. This is groundwork only; the current UI does not yet require login.


## Payment status audit foundation
Optional additive SQL foundation: `database/payment_status_audit_foundation_additive.sql`. It is not yet written by the app; see `docs/PAYMENT_STATUS_AUDIT_FOUNDATION_UPGRADE.md` before applying.


## Final integration testing
Use `docs/FINAL_INTEGRATION_TEST_CHECKLIST.md` to test the complete project on the target Windows/Qt/MySQL setup. It is a test plan, not a claim that compilation or live database tests have passed.


## Windows backup and restore
See `docs/WINDOWS_BACKUP_RESTORE_GUIDE.md` before running the optional scripts under `tools/`. Restore may alter data; test only on a disposable target first.


## Release handover
See `docs/RELEASE_NOTES_AND_HANDOVER.md` for included modules, known limitations, and the recommended final handover order. This is source delivery, not a verified compiled release.


## Windows build helper
See `docs/WINDOWS_BUILD_HELPER.md` for the optional CMake configure/build script and the required environment variables.


## Check database configuration
Run `tools/check_database_config_windows.bat` to check required local INI fields without printing the password. See `docs/DATABASE_CONFIG_CHECKER.md`. This does not test connectivity.


## Environment diagnostics
Run `tools/collect_environment_diagnostics_windows.bat` to collect basic build/DB setup checks without printing config credentials. See `docs/WINDOWS_ENVIRONMENT_DIAGNOSTICS.md`.


## Current build/integration checkpoint

For the first Windows build attempt, run `tools\\configure_and_build_windows.bat`. It saves build output to `build-logs`. See `docs/BUILD_INTEGRATION_REPAIR.md` for toolchain paths and safety notes. Compilation and live-database compatibility still need to be verified on the target Windows machine; no claim of a successful build is made until that run passes.

## Upgrade 20 — Backup verification and recovery safety

The existing database backup helper now writes a SHA-256 manifest beside each successful dump. Run `tools/Verify-HostelBackup.ps1 -BackupFile "path\to\backup.sql"` before archiving or rehearsing a restore. This verifies file consistency against the manifest and performs a basic dump-format sanity check; it cannot guarantee successful restoration. Always test restore on a separate disposable database/server. See `docs/BACKUP_RECOVERY_UPGRADE.md` and `docs/BACKUP_RECOVERY_TESTS.csv`.


## Single-package setup guide
Read `README_WORKING_PROJECT.md` first for the consolidated build and safe verification steps.
