# Build and integration repair — current checkpoint

## What this package changes

- Keeps the full integrated application and all existing modules in one ZIP.
- Updates the Windows build helper for the user's stated Qt 6.12 MSVC 2022 x64 toolchain and CMake installation.
- Saves CMake/compiler output under `build-logs` so the first real failure can be diagnosed instead of guessing.
- Stops early with a clear message if the Qt kit or Connector/C++ CMake package path is wrong.
- Keeps database schema inspection read-only. No schema migration or destructive SQL is run by the build helper.

## Important limitation

This package has **not been compiled on the user's Windows machine**. The Qt, MSVC, and Connector/C++ toolchain is not available in this packaging environment, so this is a build-readiness upgrade, not a claim that compilation has already succeeded. The next action is to run the helper and fix the exact first error shown in its log.

## Build on the user's PC

1. Extract this complete ZIP into a **new folder**. Do not merge it over an older source folder.
2. Run `tools\configure_and_build_windows.bat`.
3. The helper uses these initial values based on the environment details provided:
   - CMake: `D:\qt\Tools\CMake_64\bin\cmake.exe`
   - Qt prefix example: `D:\qt\6.12.0\msvc2022_64`
   - Visual Studio generator: `Visual Studio 17 2022` (matches a Qt MSVC 2022 kit; installing newer Build Tools does not make a Qt MSVC 2022 kit an MSVC 2026 kit).
   - Connector/C++ package example: `...\lib64\cmake\mysql-concpp`
4. If it reports that `Qt6Config.cmake` is missing, set `QT_CMAKE_PREFIX` to the actual Qt **MSVC 2022 64-bit kit root**. It must contain `lib\cmake\Qt6\Qt6Config.cmake`.
5. If it reports that `mysql-concpp-config.cmake` is missing, search inside the Connector/C++ installation for that exact filename and set `MYSQL_CONCPP_DIR` to the directory containing it. Do not guess a library filename.
6. If CMake configures but compilation fails, send the **first error and surrounding output** from `build-logs`. The log can contain local file paths, so review it before sharing. It should not contain the database password because the build does not print `database.ini`.
7. After a successful build, verify `config\database.ini` beside the executable. Do not send or upload that file. Run the application and click **Test MySQL connection**.
8. Only after the connection succeeds, test each tab against a backup/test database and compare schema names with `docs\feature_tables.md`.

## Database safety

Do not run old `schema.sql`, `rebuild_schema_clean.sql`, or allocation repair scripts against the live database. They may not match the existing schema and some historical scripts are destructive. `database/inspect_schema_readonly.sql` is for inspection only, not migration.

## What counts as complete for this stage

- CMake configure succeeds.
- All C++ sources compile and link.
- Application launches.
- MySQL connection test succeeds using the local config.
- Each module is checked against the actual database schema.

The last two steps require running on the user's Windows machine; this ZIP cannot verify them by itself.
