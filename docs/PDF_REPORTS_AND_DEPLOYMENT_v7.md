# PDF reporting and deployment notes (v7)

## PDF export

The searchable admin data pages now offer **Export PDF** alongside CSV. The PDF includes the page title, generation timestamp, table headers, and currently visible rows. Search filtering is respected, so hidden rows are not included. Text is HTML-escaped before being rendered into the PDF to avoid interpreting database values as markup.

The application now requires Qt's `PrintSupport` module in addition to Core, Gui, Widgets, and Network. Ensure the Qt 6.12 MSVC 64-bit installation includes the PrintSupport component.

## Build on Windows

1. Extract the full ZIP to a writable folder.
2. Open the root `CMakeLists.txt` in Qt Creator.
3. Select the Qt 6.12 MSVC 64-bit kit.
4. Configure `MYSQL_CONCPP_DIR` to the directory containing `mysql-concpp-config.cmake` if CMake cannot find the connector package.
5. Configure and build, then run the app against a test database first.
6. Test CSV and PDF export from Payments, Complaints, Visitors, Leave Requests, and Reports. Confirm that search-filtered rows match the exported files.

## Known limitations

- PDF export and the current service workflows still run on the UI thread. Large databases or slow network connections can make the window temporarily unresponsive.
- Email delivery is not implemented; reliable email requires explicit SMTP host, TLS, sender, and credential configuration plus failure/retry handling. Do not place SMTP credentials in source code.
- The generated CPack ZIP is a packaging archive, not a self-contained Windows installer. Qt and MySQL Connector/C++ runtime DLL deployment must be completed and tested on a clean Windows machine.
- This source package has not been compiled in the current environment because Qt development package configuration files are unavailable here. Build and integration-test on the target Windows/Qt installation before relying on the new feature.
