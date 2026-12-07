@echo off
setlocal EnableExtensions
echo === Hostel project environment diagnostics ===
echo This report avoids printing database passwords or config contents.
echo.
echo [1] Project files
if exist "%~dp0..\CMakeLists.txt" (echo CMakeLists.txt: FOUND) else (echo CMakeLists.txt: MISSING)
if exist "%~dp0..\config\database.example.ini" (echo database.example.ini: FOUND) else (echo database.example.ini: MISSING)
if exist "%~dp0..\config\database.ini" (echo database.ini: FOUND) else (echo database.ini: MISSING)
echo.
echo [2] CMake
where cmake 2>nul
if errorlevel 1 echo cmake: not found on PATH
cmake --version 2>nul
echo.
echo [3] MySQL command-line tools
where mysql 2>nul
if errorlevel 1 echo mysql.exe: not found on PATH
where mysqldump 2>nul
if errorlevel 1 echo mysqldump.exe: not found on PATH
echo.
echo [4] MySQL Windows service (if query permissions allow)
sc query MySQL80
echo.
echo [5] Qt and Connector environment variables
if defined QT_CMAKE_PREFIX (echo QT_CMAKE_PREFIX=%QT_CMAKE_PREFIX%) else (echo QT_CMAKE_PREFIX: not set)
if defined MYSQL_CONCPP_DIR (echo MYSQL_CONCPP_DIR=%MYSQL_CONCPP_DIR%) else (echo MYSQL_CONCPP_DIR: not set)
if defined CMAKE_EXE (echo CMAKE_EXE=%CMAKE_EXE%) else (echo CMAKE_EXE: not set; cmake must be on PATH for the build helper)
echo.
echo [6] Config value check
call "%~dp0check_database_config_windows.bat"
set "CONFIG_RESULT=%ERRORLEVEL%"
echo.
echo Config checker exit code: %CONFIG_RESULT%
echo.
echo Diagnostics finished. This script does not print or upload credentials and does not prove that the project builds or that MySQL login works.
exit /b 0
