# Windows configure/build helper

`tools/configure_and_build_windows.bat` automates CMake configure and Release build for a 64-bit Visual Studio generator. It does not install Qt or MySQL Connector/C++ and cannot guarantee the project will compile.

Before running, open a Developer Command Prompt for the installed Visual Studio Build Tools (so MSVC environment is configured), then set these variables for the current terminal:

```bat
set "CMAKE_EXE=D:\qt\Tools\CMake_64\bin\cmake.exe"
set "QT_CMAKE_PREFIX=D:\qt\6.12.0\msvc2022_64"
set "MYSQL_CONCPP_DIR=D:\path\to\folder\containing\mysql-concpp-config.cmake"
set "VS_GENERATOR=Visual Studio 18 2026"
```

Adjust the Qt prefix and Connector/C++ package directory to the actual installation. `MYSQL_CONCPP_DIR` should be the directory that directly contains `mysql-concpp-config.cmake`, not necessarily the connector's top-level folder.

Then run from the project root:

```bat
tools\configure_and_build_windows.bat
```

The helper creates a `build` directory in the project root and stops on configure or build errors. If CMake says the generator is unavailable, run `cmake --help` and set `VS_GENERATOR` to an installed generator. If Qt or Connector/C++ is not found, check the exact paths rather than copying DLLs at random.

This script does not configure the database, run migrations, or start the application. After a successful build, verify the executable output and local `config/database.ini`; test on a backed-up development database first. The script has not been executed on the target Windows machine.
