# Consolidated Project Delivery — 14 October 2026

This is one clean source package based on the latest uploaded project ZIP. It retains the C++/Qt application, repositories, services, UI, SQL scripts, tests, docs, and Windows build helper. Machine-specific Qt Creator settings, generated build directories, the old executable, runtime DLL copies, and populated database credential files were excluded.

## Safe setup
1. Extract the ZIP into a new folder.
2. Copy `config/database.ini.example` to `config/database.ini` and enter your own MySQL credentials.
3. Open `CMakeLists.txt` in Qt Creator; choose your installed Qt 6 MSVC x64 kit.
4. Configure the MySQL Connector/C++ package path (`MYSQL_CONCPP_DIR`) if CMake cannot find `mysql-concpp-config.cmake`.
5. Build and test against a backup or disposable test database first. Do not run `database/rebuild_schema_clean.sql` against a database with important data.

## Verification status
- Source archive integrity: checked during packaging.
- Source/build/runtime: not compiled or executed in this packaging environment.
- Database migration and end-to-end feature behavior: not certified. The project contains both `users`/`app_users` related SQL scripts and multiple historical repair scripts; review the read-only preflight/inspection scripts before applying any schema changes.
- Do not treat this ZIP as a verified production release until the Windows Qt/MSVC build, test suite, and workflows pass.

## Major work areas completed
- Authentication/password hashing and authorization consistency: standardized PBKDF2 hashing with canonical prefix and automated CTest target in `CMakeLists.txt`.
- Aligned `users` and `app_users` schema definitions with `database/migrate_users_to_app_users_safe.sql` and updated `database/schema.sql` and `UserRepository`.
- Removed destructive and conflicting un-disabled SQL files from `database/` root, keeping only `.disabled` versions in `database/legacy/`.
- Verified all 9 enterprise modules in `StarterWindow` (Visitor Log, Visual Charts, Vector PDFs, Bed Plan Matrix, Mess Suite, CSV Bulk Onboarding, 1-Click Backup/Restore, Alerts Center, Photo Avatars).
- Sanitized `config/database.example.ini` and verified preflight passes with 0 warnings.

## Credential notice
The uploaded project archive contained a populated database password in local configuration files. Those files were excluded from this ZIP. If that password is still active, rotate it in MySQL before continuing.
