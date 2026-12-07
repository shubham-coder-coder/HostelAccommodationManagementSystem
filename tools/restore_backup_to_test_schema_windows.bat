@echo off
setlocal EnableExtensions

rem DANGER: This imports SQL into the named target schema. Use a dedicated TEST schema only.
rem This helper intentionally requires a target schema with the exact prefix hostel_restore_test_.
rem Required environment variables: MYSQL_HOST, MYSQL_PORT, MYSQL_USER, MYSQL_PWD
rem Optional: MYSQL_EXE (full path to mysql.exe)
rem Usage: restore_backup_to_test_schema_windows.bat backup.sql hostel_restore_test_YYYYMMDD

if "%~1"=="" (
  echo Usage: %~nx0 backup.sql hostel_restore_test_YYYYMMDD
  exit /b 2
)
if "%~2"=="" (
  echo Usage: %~nx0 backup.sql hostel_restore_test_YYYYMMDD
  exit /b 2
)
echo %~2| findstr /b /c:"hostel_restore_test_" >nul
if errorlevel 1 (
  echo ERROR: Refusing target. Target schema must begin with hostel_restore_test_
  exit /b 3
)
if not exist "%~1" (
  echo ERROR: Backup file not found.
  exit /b 4
)
if "%MYSQL_USER%"=="" (
  echo ERROR: Set MYSQL_USER in your current terminal first.
  exit /b 5
)
if "%MYSQL_PWD%"=="" (
  echo ERROR: Set MYSQL_PWD securely in your current terminal first.
  exit /b 5
)

set "MYSQL_EXE_ARG=mysql"
if not "%MYSQL_EXE%"=="" set "MYSQL_EXE_ARG=%MYSQL_EXE%"
set "HOST_ARG=127.0.0.1"
if not "%MYSQL_HOST%"=="" set "HOST_ARG=%MYSQL_HOST%"
set "PORT_ARG=3306"
if not "%MYSQL_PORT%"=="" set "PORT_ARG=%MYSQL_PORT%"

echo Creating target test schema "%~2" if needed...
"%MYSQL_EXE_ARG%" --host="%HOST_ARG%" --port="%PORT_ARG%" --user="%MYSQL_USER%" -e "CREATE DATABASE IF NOT EXISTS `%~2`;"
if errorlevel 1 (
  echo ERROR: Could not create or access test schema.
  exit /b 6
)
echo Restoring "%~1" into "%~2"...
echo WARNING: If the SQL file contains CREATE DATABASE or USE statements, it may target a different schema.
echo Review the SQL dump first; this script cannot safely rewrite arbitrary SQL dumps.
"%MYSQL_EXE_ARG%" --host="%HOST_ARG%" --port="%PORT_ARG%" --user="%MYSQL_USER%" "%~2" < "%~1"
if errorlevel 1 (
  echo ERROR: Restore failed. The test schema may be partially populated; inspect and recreate it before retrying.
  exit /b 7
)
echo Restore command completed. Reconcile table counts and totals before testing the application.
exit /b 0
