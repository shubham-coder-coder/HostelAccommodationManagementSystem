# Preflight and manual verification

This upgrade adds a read-only PowerShell preflight. It checks required files and that source/header paths referenced in `CMakeLists.txt` exist. It does **not** claim that the project compiles or that database queries match the user's schema.

## 1. Run the preflight (Windows PowerShell)

From the extracted project root:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\tools\Verify-Project.ps1
```

A passing result verifies file presence and CMake path references only.

## 2. Configure and build in Qt Creator

1. Keep the previous project folder unchanged; extract this ZIP to a new folder.
2. Open this folder's `CMakeLists.txt` in Qt Creator.
3. Select the Qt 6 MSVC 2022 64-bit kit matching the installed Qt build.
4. Set `MYSQL_CONCPP_DIR` to the directory containing `mysql-concpp-config.cmake`, if CMake cannot find it automatically.
5. Configure, then build. Save the **first** actual CMake/compiler error if it fails; later errors can be cascading errors.

## 3. Test without risking real records

- Back up the database first using `tools/Backup-HostelDatabase.ps1`.
- Verify the local `config/database.ini` separately; never share it because it may contain credentials.
- Start the app and use **Test MySQL connection**.
- Refresh each tab and verify errors are visible when optional tables/columns are missing.
- Test add/edit/delete only with a disposable test record and confirm the change in MySQL.
- Export a small CSV and inspect its encoding and contents.
- Do not run schema creation, destructive migrations, or restore commands against the only copy of real data.

## 4. What remains unverified

This bundle has not been compiled using the user's Windows Qt/MSVC/MySQL Connector installation. The preflight cannot validate Connector/C++ binary compatibility, CMake package target names, database credentials, table/column compatibility, runtime DLL deployment, or CRUD behavior. Those require the user's local environment and a test database.
