# Start here — Hostel Accommodation Management System

See [MASTER_UPGRADE_CHECKLIST.md](../MASTER_UPGRADE_CHECKLIST.md) for the current implementation and release verification status.

1. Read `README_WORKING_PROJECT.md`.
2. Install Qt 6.12 MSVC 2022 64-bit, Visual Studio C++ tools, CMake, MySQL Server, and the matching MySQL Connector/C++.
3. Copy `config/database.example.ini` to `config/database.ini` and enter credentials for a least-privilege local MySQL account. Never share `database.ini`.
4. Open `CMakeLists.txt` in Qt Creator and configure the Qt MSVC kit and Connector/C++ package path.
5. Build, then use the read-only database preflight scripts before making schema changes.
6. Test on a backup/disposable database before using real records.

## Current architecture notes

The live entry point is `src/main.cpp` → `AuthDialog` → `StarterWindow`. Repository/service files are now included in the CMake target and the shared `PasswordHasher` is used by login, but not every screen has been migrated to call the service layer. `MainWindow`/`LoginWindow` remain alternate UI code and are not the active entry path.

## Schema caution

The running authentication flow uses `app_users`; the legacy domain schema still defines `users` for some foreign keys. `database/app_users_auth_foundation_additive.sql` is the current auth-table foundation. `database/auth_users_foundation_additive.sql` is legacy/conflicting and should not be run for a fresh setup. Do not run `rebuild_schema_clean.sql` or any repair script on a database containing real data. Use the read-only preflight and inspect the actual schema first. A fully unified domain/auth migration still requires a deliberate migration for the target database.

## Verification status

Static package checks only. This environment cannot verify your exact Windows Qt/MSVC/Connector build or live MySQL CRUD behavior. The Windows build helper and CRUD checklist are included for final verification.
