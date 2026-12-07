# Project Source Audit — 14 October 2026

## Scope and method

The uploaded archive was checked for ZIP integrity, source inventory, CMake source references, local credential files, generated build output, and obvious UI credential disclosure. The archive contained 518 entries before cleanup. The CMake target referenced 62 C++ source/header paths; all 62 paths existed. The source tree contains 62 C++ files (approximately 10,000 lines), so this document records a static package/source audit, not a claim that every runtime path has been proven by execution.

## Changes made in this package

- Removed `config/database.ini` and `bin/database.ini` from the distributable because they contained a configured password. If the password was shared or remains active, rotate it in MySQL and keep local credentials only in an ignored local `config/database.ini`.
- Removed stale build directories, Qt Creator per-user metadata, and the bundled executable/libraries so they cannot be mistaken for a build of the current source tree.
- Retained `config/database.example.ini` as the safe template.
- Removed visible demo username/password combinations from the unused alternate `LoginWindow` UI; it now points to first-admin setup documentation instead.
- Added `build-logs/` and `bin/` to `.gitignore`.
- Retained existing SQL and repair scripts for review, but they must not be run blindly against a live database. Some scripts are explicitly destructive or overlap in authentication schema definitions.

## Findings still requiring implementation/verification

1. `main.cpp` currently launches `AuthDialog` and `StarterWindow`; `LoginWindow` and `MainWindow` are alternate UI paths. The presence of all three paths remains an architectural duplication to resolve deliberately.
2. `CMakeLists.txt` includes repository and service files, but inclusion in the target does not prove the active UI uses all services.
3. Authentication schema scripts overlap (`users` versus `app_users`, and multiple additive definitions). A safe migration needs a read-only snapshot of the actual local schema and a backup before any change.
4. Feature availability depends on the actual database tables/columns. No schema migration was executed.
5. The Windows Qt/MSVC/MySQL Connector toolchain is not available in this audit environment. Compilation, authentication tests, and live CRUD workflows remain unverified.

## Safe next verification on Windows

1. Copy `config/database.example.ini` to `config/database.ini` and set local credentials. Never upload or share that file.
2. Open the root `CMakeLists.txt` in Qt Creator and configure using the installed Qt MSVC kit and Connector/C++ package.
3. Build, then run read-only preflight/diagnostic SQL against a backup or disposable schema.
4. Test login, student/room CRUD, allocation/vacate transactions, payments, and each optional module before using real records.

This package is a cleaned and reviewed source package, not a claim of a verified working release.
