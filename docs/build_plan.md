# Implementation plan and checkpoints

This is the one-time plan. We keep one repository and move to the next checkpoint only after the current one builds and passes its tests.

## Phase 1 — Project structure and CMake (current checkpoint)

Create the Qt Widgets target and separate `include/` and `src/` source trees. Confirm Qt Creator configures and builds with the MSVC 64-bit kit.

**Pass condition:** CMake configuration and compilation succeed; app window opens.

## Phase 2 — MySQL schema and seed data (included)

Execute `database/schema.sql`, then execute `database/seed.sql` once. Inspect tables, foreign keys and sample rows in Workbench.

**Pass condition:** all tables exist and sample rows can be queried.

## Phase 3 — database manager (included)

`DatabaseConfig` reads a local INI file, `DatabaseManager` connects and runs a parameterized-friendly test query, and `Transaction` provides a rollback-safe building block.

**Pass condition:** GUI button displays MySQL server version and `hostel_management`, and a stopped server/wrong password produces a useful error instead of a crash.

## Phase 4 — OOP models

Implement models and value types with private state and validation. Add compilation tests before database mapping.

## Phase 5 — authentication

Implement PBKDF2-SHA256 verification with per-password random salts, `AuthenticationService`, role enum, login window and logout/session state. Use parameterized statements. Every protected service validates the authenticated role; hiding buttons is not authorization.

## Phase 6 — student and room management

Implement repositories, services, `QTableView` models, add/edit forms, filters and deactivation.

## Phase 7 — allocation, checkout, transfer

Add transactions and row locking to protect concurrent changes; enforce capacity, maintenance, one active allocation and occupancy consistency.

## Phase 8 — payments

Record payment transactions, apply payments to charges, calculate remaining balances, and show receipt details. Do not store card credentials or process actual card/UPI transfers.

## Phase 9 — complaints, visitors, leave requests

Implement student submission/warden workflow and current visitor check-in/check-out.

## Phase 10 — dashboards and reports

Use aggregation queries for occupancy, dues, complaints and leave; allow filters and CSV export.

## Phase 11 — integration and security

Verify every role, invalid inputs, database failure cases, transaction rollbacks, and cross-module references. Improve logging, documentation and demonstration workflow.
