@echo off
setlocal
if "%~1"=="" (
  echo Usage: restore_database_windows.bat "full-path-to-backup.sql"
  echo WARNING: This imports SQL into the database names encoded in the dump.
  exit /b 2
)
if not exist "%~1" (
  echo ERROR: Backup file not found: %~1
  exit /b 2
)
echo WARNING: Import may overwrite or alter data depending on the SQL in the file.
echo The dump's database statements determine the target database.
echo Prefer testing restore into a separate disposable MySQL instance/database first.
set /p "CONFIRM=Type RESTORE to continue: "
if /I not "%CONFIRM%"=="RESTORE" (
  echo Cancelled.
  exit /b 1
)
where mysql >nul 2>nul
if errorlevel 1 (
  echo ERROR: mysql client was not found on PATH.
  exit /b 1
)
echo You will be prompted for the MySQL password.
mysql --host=127.0.0.1 --port=3306 --user=hostel_project_app --default-character-set=utf8mb4 < "%~1"
if errorlevel 1 (
  echo ERROR: Restore command failed. Inspect the output and verify the target before retrying.
  exit /b 1
)
echo Import command completed. Validate the restored database before using the application.
