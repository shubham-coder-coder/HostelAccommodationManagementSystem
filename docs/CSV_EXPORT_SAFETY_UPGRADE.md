# CSV export safety upgrade

## What changed

- Both **Export current tab to CSV** and **Export report to CSV** now share one CSV-cell formatter.
- CSV fields remain quoted and embedded double quotes are escaped.
- Values beginning with `=`, `+`, `-`, `@`, tab, or carriage return are prefixed with an apostrophe before being written. This reduces the risk of spreadsheet formula injection when user-entered names, descriptions, phone fields, or notes are opened in spreadsheet software.
- Report exports now include a UTF-8 BOM, matching the current-tab export for spreadsheet compatibility.

## Manual verification in Qt Creator

1. Configure and build with the same Qt 6 MSVC kit and MySQL Connector/C++ package used by the project.
2. Open a tab with data and export it to CSV; confirm commas, quotes, and line breaks remain inside their fields.
3. If test data is available, export a text field beginning with `=1+1` or `@SUM(A1:A2)` and confirm the exported cell begins with an apostrophe inside the quoted field.
4. Export the Reports tab and confirm UTF-8 text displays correctly.
5. Test with a copy of the database or non-sensitive sample data first.

## Limitations

This is a source-level change. A successful compile and live GUI export test still need to be performed on the target Windows/Qt environment. No database schema or records are changed by this upgrade.
