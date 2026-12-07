# Consolidated upgrade revision v4

## Implemented in this revision

- Added `AttendanceTableModel`, a read-only `QAbstractTableModel` adapter for attendance snapshots. It keeps the presentation layer separate from SQL access and is suitable for `QTableView` plus `QSortFilterProxyModel`.
- Extended the existing database-independent regression test executable to cover the attendance model's dimensions, display mapping, normalized status, and safe row lookup.
- Changed current-table CSV export to use `QSaveFile`, so a failed export does not leave a partially-written destination file. Existing UTF-8 BOM and formula-injection prefix handling remain in place.
- Added a thread-affinity guard to `DatabaseManager::connection()`. A manager's connection must only be accessed on the thread where it was opened.

## Connection/threading contract

The project does not claim to implement a connection pool. MySQL Connector/C++ connections must not be shared across worker threads. If background database work is introduced, create and destroy a separate `DatabaseManager` inside each worker thread, pass only copied data back to the UI thread, and do not pass `sql::Connection`, `sql::ResultSet`, or `sql::PreparedStatement` objects between threads. A bounded pool should only be introduced after the connector version's thread-safety and lifetime rules are verified.

## Still not complete / must be verified

- `AttendanceTableModel` is a reusable model foundation; the current attendance workflow is not yet connected to a visible `QTableView` screen.
- Existing legacy `StarterWindow` code still performs SQL access directly. A full repository/service migration is not complete.
- Role enforcement still needs a complete route-by-route audit across all UI actions and the deployed authentication schema.
- There is no implemented connection pool, worker-thread report pipeline, SMTP/email report service, or installer validated on Windows.
- The current CSV export is atomic, but it still gathers the table snapshot on the UI thread. For very large reports, move the immutable snapshot serialization to a worker thread.
- This revision has not been compiled in the current environment because Qt 6 development packages and MySQL Connector/C++ CMake package files are unavailable here. Run the target Windows build and CTest before relying on it.
- Back up the live database before applying any schema migration.
