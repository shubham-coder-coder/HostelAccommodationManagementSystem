# Keyboard table copy upgrade

- Added `Ctrl+C` support to tables created by `setupTable()`.
- Copies selected cells as tab-separated text, preserving row boundaries with newlines.
- Hidden columns are skipped and embedded tabs/newlines are flattened to keep clipboard output spreadsheet-friendly.
- Existing right-click **Copy selected row** behavior remains available.
- No database schema, query, or data behavior changed.

Build/visual verification is intentionally pending until the planned combined UI test pass.
