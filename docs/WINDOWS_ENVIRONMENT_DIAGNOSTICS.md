# Windows environment diagnostics

Run `tools\\collect_environment_diagnostics_windows.bat` from the extracted project. It checks for key project files, reports whether CMake and MySQL command-line tools are discoverable, queries the Windows `MySQL80` service, prints whether the Qt/Connector environment variables are set, and invokes the database config checker.

It deliberately does not print `database.ini` or the password. It does not compile the project or connect to MySQL. Some commands may report missing tools if they are installed but not on `PATH`; that is a diagnostic, not necessarily proof that they are absent.

If asking for help, share only the relevant error text. Review output first and remove any personal filesystem paths you do not want to disclose.
