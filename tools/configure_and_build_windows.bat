@echo off
setlocal EnableExtensions
rem Build with the same toolchain as the installed Qt kit: MSVC 2022 x64.
rem Optional overrides:
rem   CMAKE_EXE       full path to cmake.exe
rem   QT_CMAKE_PREFIX Qt kit prefix (folder containing lib\cmake\Qt6\Qt6Config.cmake)
rem   MYSQL_CONCPP_DIR folder containing mysql-concpp-config.cmake
rem   VS_GENERATOR    defaults to Visual Studio 17 2022

if "%CMAKE_EXE%"=="" set "CMAKE_EXE=D:\qt\Tools\CMake_64\bin\cmake.exe"
if not exist "%CMAKE_EXE%" (
  where cmake >nul 2>nul
  if not errorlevel 1 set "CMAKE_EXE=cmake"
)
if "%QT_CMAKE_PREFIX%"=="" set "QT_CMAKE_PREFIX=D:\qt\6.12.0\msvc2022_64"
if "%MYSQL_CONCPP_DIR%"=="" set "MYSQL_CONCPP_DIR=D:\major project\mysql-connector-c++-26.7.0-winx64\mysql-connector-c++-26.7.0-winx64\lib64\cmake\mysql-concpp"
if "%VS_GENERATOR%"=="" set "VS_GENERATOR=Visual Studio 17 2022"

set "PROJECT_DIR=%~dp0.."
for %%I in ("%PROJECT_DIR%") do set "PROJECT_DIR=%%~fI"
set "BUILD_DIR=%PROJECT_DIR%\build"
set "LOG_DIR=%PROJECT_DIR%\build-logs"
if not exist "%LOG_DIR%" mkdir "%LOG_DIR%"
set "LOG_FILE=%LOG_DIR%\build-%DATE:~-4%%DATE:~4,2%%DATE:~7,2%-%TIME:~0,2%%TIME:~3,2%%TIME:~6,2%.log"
set "LOG_FILE=%LOG_FILE: =0%"

echo === Hostel project build and integration check ===
echo Project: "%PROJECT_DIR%"
echo Build log: "%LOG_FILE%"
echo.

if not exist "%PROJECT_DIR%\CMakeLists.txt" (
  echo ERROR: CMakeLists.txt not found. Extract the complete ZIP and run this script from its tools folder.
  exit /b 2
)
if /I not "%CMAKE_EXE%"=="cmake" if not exist "%CMAKE_EXE%" (
  echo ERROR: CMake was not found at "%CMAKE_EXE%".
  echo Set CMAKE_EXE to the full path to cmake.exe, or make cmake available on PATH.
  exit /b 2
)
if not exist "%QT_CMAKE_PREFIX%\lib\cmake\Qt6\Qt6Config.cmake" (
  echo ERROR: Qt6Config.cmake not found under "%QT_CMAKE_PREFIX%".
  echo Set QT_CMAKE_PREFIX to the Qt MSVC 2022 64-bit kit prefix.
  echo Example only: D:\qt\6.12.0\msvc2022_64
  exit /b 2
)
if not exist "%MYSQL_CONCPP_DIR%\mysql-concpp-config.cmake" (
  echo ERROR: mysql-concpp-config.cmake not found directly under "%MYSQL_CONCPP_DIR%".
  echo Search your Connector/C++ installation for the exact file name.
  echo Set MYSQL_CONCPP_DIR to the directory that contains that file.
  echo Do not point to the include folder or blindly link a .lib file.
  exit /b 2
)

echo [1/2] CMake configure...
"%CMAKE_EXE%" -S "%PROJECT_DIR%" -B "%BUILD_DIR%" -G "%VS_GENERATOR%" -A x64 -DCMAKE_PREFIX_PATH="%QT_CMAKE_PREFIX%" -DMYSQL_CONCPP_DIR="%MYSQL_CONCPP_DIR%" > "%LOG_FILE%" 2>&1
set "RESULT=%ERRORLEVEL%"
type "%LOG_FILE%"
if not "%RESULT%"=="0" (
  echo.
  echo CONFIGURE FAILED with exit code %RESULT%.
  echo Log saved at "%LOG_FILE%"
  exit /b %RESULT%
)

echo.
echo [2/2] Build Release...
"%CMAKE_EXE%" --build "%BUILD_DIR%" --config Release --parallel >> "%LOG_FILE%" 2>&1
set "RESULT=%ERRORLEVEL%"
type "%LOG_FILE%"
if not "%RESULT%"=="0" (
  echo.
  echo BUILD FAILED with exit code %RESULT%.
  echo Log saved at "%LOG_FILE%"
  exit /b %RESULT%
)

echo.
echo BUILD SUCCEEDED. This proves compilation only; it does not prove live database schema compatibility.
echo Log saved at "%LOG_FILE%"
echo Next: run the executable, click Test MySQL connection, then test each tab with a database backup available.
exit /b 0
