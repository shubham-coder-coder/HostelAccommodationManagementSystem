# Hostel Accommodation Management System — Single Project Package

This ZIP is the consolidated source project. Extract the whole ZIP into a new folder; do not merge it into an older copy.

## Build on the target Windows machine

1. Install/use Qt 6.12 MSVC 2022 64-bit, Visual Studio C++ build tools, CMake, and the MySQL Connector/C++ package compatible with this project.
2. Copy `config/database.example.ini` to `config/database.ini` and enter the local MySQL connection details. Never share `database.ini`.
3. Open `CMakeLists.txt` in Qt Creator and select the Qt 6 MSVC 64-bit kit. Configure the Connector/C++ CMake package path if Qt Creator cannot find `mysql-concpp-config.cmake`.
4. Alternatively, run `tools\configure_and_build_windows.bat` from the extracted project. It writes logs to `build-logs`. If a path differs on your PC, set the environment variables described at the top of the script.
5. After a successful build, launch the generated executable from the build output and use **Test MySQL connection**. Test create/edit/delete and each optional module against a backed-up or disposable database before real use. This source revision intentionally omits the previous prebuilt executable because it would not include the latest source changes.

## Database safety

- The received archive contained a populated `config/database.ini`; it has been removed from this distributable. If that password was real or the archive was shared, rotate it in MySQL and update only your local ignored config file.

- This package does not include a real `database.ini` or database password.
- Do not run SQL repair/migration scripts against your only copy of the database.
- Complaints, visitors, and leave requests require their documented tables; the app does not automatically create them.
- Schema compatibility depends on your actual database columns. Compare with `docs/feature_tables.md` and use the read-only preflight SQL before making any schema changes.

## Honest verification status

The archive structure and required source paths can be checked without the target Windows toolchain. This environment does not have the user's exact Qt/MSVC/MySQL Connector/C++ setup, so this package is **not represented as compiled or runtime-verified**. A successful build and a successful database CRUD test are required before calling it a working release.
