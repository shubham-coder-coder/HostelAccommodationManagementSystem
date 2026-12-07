@echo off
setlocal EnableExtensions

rem Upgrade 8: template helper. Review before use; do not put passwords in this file.
rem Required environment variables: MYSQL_HOST, MYSQL_PORT, MYSQL_USER, MYSQL_PWD
rem Optional: MYSQLDUMP_EXE (full path to mysqldump.exe)
rem Usage: backup_database_windows.bat database_name output_file.sql

if "%~1"=="" (
  echo Usage: %~nx0 database_name output_file.sql
  exit /b 2
)
if "%~2"=="" (
  echo Usage: %~nx0 database_name output_file.sql
  exit /b 2
)
if "%MYSQL_USER%"=="" (
  echo ERROR: Set MYSQL_USER in your current terminal first.
  exit /b 3
)
if "%MYSQL_PWD%"=="" (
  echo ERROR: Set MYSQL_PWD securely in your current terminal first.
  exit /b 3
)

set "DUMP_EXE=mysqldump"
if not "%MYSQLDUMP_EXE%"=="" set "DUMP_EXE=%MYSQLDUMP_EXE%"
set "HOST_ARG=127.0.0.1"
if not "%MYSQL_HOST%"=="" set "HOST_ARG=%MYSQL_HOST%"
set "PORT_ARG=3306"
if not "%MYSQL_PORT%"=="" set "PORT_ARG=%MYSQL_PORT%"

echo Creating backup for database "%~1"...
"%DUMP_EXE%" --host="%HOST_ARG%" --port="%PORT_ARG%" --user="%MYSQL_USER%" --single-transaction --routines --triggers --events --databases "%~1" --result-file="%~2"
if errorlevel 1 (
  echo ERROR: Backup command failed. Inspect client installation and permissions.
  exit /b 4
)
if not exist "%~2" (
  echo ERROR: Backup file was not created.
  exit /b 5
)
for %%F in ("%~2") do if %%~zF LEQ 0 (
  echo ERROR: Backup file is empty.
  exit /b 6
)
echo Backup file created and non-empty: "%~2"
echo NOTE: Restore and reconcile this backup in a separate test schema before relying on it.
exit /b 0
