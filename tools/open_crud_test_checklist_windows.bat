@echo off
setlocal
cd /d "%~dp0.."
echo ============================================================
echo Hostel Accommodation Management System - CRUD Test Checklist
echo ============================================================
echo.
if not exist "docs\CRUD_WORKFLOW_TESTING_UPGRADE.md" (
  echo ERROR: CRUD workflow testing guide was not found.
  exit /b 2
)
start "" notepad "docs\CRUD_WORKFLOW_TESTING_UPGRADE.md"
start "" notepad "docs\CRUD_TEST_RESULTS_TEMPLATE.csv"
echo Opened the checklist and results template.
echo Run tests only after the application builds. Use test data and back up the database first.
echo Do not share database.ini or passwords when reporting errors.
exit /b 0
