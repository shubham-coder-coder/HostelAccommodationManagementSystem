# Consolidated upgrades and verification status

This archive consolidates the existing HostelOS C++/Qt/MySQL source, UI upgrades, database scripts, service/repository code, and Windows build helper. It also includes a startup/dashboard layout correction.

## Changes in this package

- Dashboard is hosted in a vertical `QScrollArea`, so chart cards and legends remain reachable on short displays and with Windows scaling.
- Sidebar has its own vertical scroll area, keeping lower navigation entries accessible.
- The top database badge uses short labels (`MySQL OK` / `Offline`) and carries detailed diagnostics in its tooltip instead of expanding the header.
- Theme-aware dashboard heading styling is retained.
- The local `config/database.ini`, old executable, Qt Creator user metadata, and generated build tree are intentionally excluded.
- The safe `config/database.example.ini` remains as the template.

## Setup

1. Extract the ZIP to a new folder.
2. Copy `config/database.example.ini` to `config/database.ini`.
3. Set the host, database, username, and password for your own local MySQL account. Never share the populated `database.ini`.
4. Open `CMakeLists.txt` in Qt Creator and select the Qt 6 MSVC 64-bit kit matching the installed MySQL Connector/C++ library.
5. Configure and build. `tools/configure_and_build_windows.bat` is also available; adjust its environment variables if your install paths differ.
6. Run the app and use **Test DB** before exercising data-changing workflows. Back up the database first.

## Database safety

Do not run `database/rebuild_schema_clean.sql` against a database containing real data. Inspect the read-only preflight and compatibility scripts first. The schema currently contains legacy/alternate authentication definitions and optional modules; the archive does not claim those schemas have been migrated into one canonical schema. Do not run migrations against production data without a verified backup and a migration plan.

## Verification status

- ZIP integrity is checked during packaging.
- Source changes were reviewed textually and CMake-listed files are checked for presence.
- A full Qt/MSVC build and live MySQL integration run are not performed in this packaging environment. Therefore this is a consolidated source package, not a claim of a fully verified release.

## Major engineering work still requiring verification

- Resolve `users` versus `app_users` authentication/schema divergence without losing account data.
- Audit service/repository integration with the active `StarterWindow` UI.
- Verify allocation transactions and occupancy invariants against the actual schema.
- Verify payment statuses/ledger calculations against real schema definitions.
- Run automated unit/integration tests and end-to-end CRUD checks in a disposable test database.
