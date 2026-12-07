# Startup layout and reports fix

## Changes
- The compact database status badge no longer wraps long error text. Detailed report diagnostics are kept in its tooltip / report table so a missing optional table cannot stretch the entire top header vertically during first launch.
- The dashboard heading now uses a theme-aware object name instead of a hard-coded white inline color, so it remains readable in both light and dark themes.
- Optional report queries (payments, leave requests, complaints, and visitor entries) are isolated. If one optional table or column is absent, the other report metrics still load and the affected module is marked `Unavailable` with the database diagnostic.
- Report refresh no longer overwrites the database connection badge with a long report-specific warning.

## Verification status
Source-level change only. Rebuild with the project's Qt 6 MSVC kit and check the first launch without clicking Refresh. Verify both light and dark themes and a database with optional tables missing. This package was not compiled in this environment.
