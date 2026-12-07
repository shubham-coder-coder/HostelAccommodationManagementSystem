# Upgrade 21 — Reports and Data Export Review

This upgrade consolidates the existing report dashboard and CSV export behavior into a release-review checklist. It preserves the current database schema and does not add migrations.

## Existing report dashboard

The Reports tab summarizes student counts, active rooms and bed occupancy, payment totals by recognized status labels, leave requests, complaints, and visitor entries. Use **Refresh reports** to query the connected database and **Export report to CSV** to save the currently displayed report rows.

The general **Export current tab to CSV** action (also Ctrl+E) exports visible rows and visible columns from the selected table. Hidden internal ID columns and rows filtered out by the current search are omitted. CSV fields are quoted and spreadsheet formula prefixes are neutralized by the shared CSV helper.

## Interpretation cautions

- The totals are operational summaries, not audited financial statements.
- Payment totals are sums of payment-record amounts by status labels; they are not proof of amounts due, refunds, or a student-specific outstanding balance.
- Occupancy is based on the `rooms.occupied_beds` and `rooms.capacity` values currently stored. Reconcile these against allocations before relying on the percentage.
- Complaints, visitors, and leave requests depend on the corresponding optional tables and expected column names existing in the connected schema.
- An SQL/query error can leave a partial dashboard populated; treat any visible report error/status warning as a reason not to rely on the export.
- CSV export is not a signed or immutable audit record. Keep exported files in an appropriately protected location.

## Release validation

Run the cases in `REPORTS_EXPORT_RELEASE_TESTS.csv` after the complete application is built on the target Windows/Qt/MySQL environment. Use a non-production database copy for CRUD and status-changing tests. This package itself does not claim a successful Windows compile or live-schema validation.
