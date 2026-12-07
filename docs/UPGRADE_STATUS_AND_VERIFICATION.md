# Upgrade package status and verification guide

## Changes included in this package

- Removed populated `database.ini` files from the source, binary, and generated-build locations. A blank-password `database.ini.example` is supplied instead.
- Removed generated CMake build trees and Qt Creator per-user state from the distributable ZIP. The prebuilt application and its shipped runtime DLLs are retained in `bin/`.
- Added `CMakePresets.json` for reproducible Debug/Release configure, build, and test presets on the configured Windows/MSVC/Qt environment.
- Added CPack ZIP packaging rules to `CMakeLists.txt`.
- Retained the existing repository/service separation, prepared-statement based repositories, role enum, PBKDF2-SHA256 password hasher, and offline password-hasher test target.

## Security notes

- Password hashes are not encrypted passwords. The existing implementation uses salted PBKDF2-SHA256 via Qt, not bcrypt/Argon2. This is a password-hashing design; changing algorithms needs a migration/rehash strategy.
- The source contains `UserRole` values `ADMIN`, `WARDEN`, and `STUDENT`, but role-based authorization must be enforced at every privileged service/action. A role enum and login alone do not prove complete RBAC.
- Database repositories use MySQL Connector/C++ prepared statements in inspected methods. Continue auditing every SQL call, especially dynamic identifiers (which cannot be bound as values).
- Do not commit or share `database.ini`. Configure secrets on the target machine, preferably through a protected local config or environment/secret manager. Use a least-privilege MySQL account; do not use root.
- If a previous archive containing real credentials was shared or uploaded somewhere, rotate that MySQL user's password.

## Build and test (Windows)

1. Install the matching Qt 6 Widgets/Network MSVC kit, Visual Studio C++ build tools, CMake, and MySQL Connector/C++.
2. Set `MYSQL_CONCPP_DIR` to the directory containing `mysql-concpp-config.cmake`. Open a Qt/VS developer shell so `cl.exe`, `nmake`, and `jom` are available.
3. Configure/build:
   - `cmake --preset windows-msvc-release`
   - `cmake --build --preset release`
   - `ctest --preset release-tests`
4. The executable needs a private `database.ini` next to it. Copy `database.ini.example` to `database.ini` and fill in the correct local connection values; do not distribute the populated file.
5. Run the application against a disposable/test schema first. Verify login, student CRUD, rooms, allocations, payments, and any optional modules individually.

## Important limitations — not claimed as completed

The package has not been compiled or launched in this environment, and no live MySQL schema is available here for integration testing. Therefore this delivery does not claim end-to-end correctness. The following substantial items still require implementation and verification before describing the system as fully upgraded:

- A consistent schema migration and integration tests for the actual database. Existing project versions may use both `users` and `app_users` and may differ in optional tables/columns.
- Full RBAC enforcement on each operation (not merely role storage/login).
- Connection pooling: the current `DatabaseManager` owns a single connection; that is not a pool. A safe pool needs per-thread connections and lifecycle/transaction tests.
- MVC table-model conversion throughout all screens, complete search/filter/export (including PDF/Excel), and background execution for expensive reports.
- Attendance and GPA/grade calculation modules, plus verified analytics and email/PDF delivery.
- Production-grade backup/restore validation, installer bundling of the exact Qt SQL/runtime dependencies, and CI on a machine with the required Qt/MySQL toolchain.

## Packaging

After a successful local build, `cpack` produces a ZIP install package. CPack alone does not bundle all Qt/MySQL DLLs. For a Windows deployment, run Qt's `windeployqt` against the built executable and manually include the matching MySQL Connector/C++ runtime DLLs, then test on a clean Windows machine.
