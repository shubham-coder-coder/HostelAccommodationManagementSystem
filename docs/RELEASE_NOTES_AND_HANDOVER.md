# Release notes and handover

## Included in this package

This is the integrated source package, not a verified compiled release. It contains the Qt 6/C++17 desktop application source, CMake project, configuration example, database diagnostics/reconciliation SQL, user-facing module source, CSV/report features, payment HTML record export, payment status update action, optional additive schema foundations, and setup/test/backup documentation.

## Important known limitations

- The Windows Qt/MSVC/MySQL Connector build has not been compiled or run in this environment.
- Compatibility with the live database has not been verified. Existing table and column names must be checked using the read-only preflight SQL.
- The application currently does not enforce login or admin/staff permissions.
- The payment audit table foundation is not yet written by the application; payment status changes do not yet have an enforced immutable audit trail.
- Payment status edits can affect reports. Verify status changes against a test database before relying on reports for real accounting.
- The HTML payment record is a printable record, not a tax invoice or proof of bank settlement.
- Optional complaints, visitor and leave tabs depend on the corresponding tables and column names documented in `docs/feature_tables.md`.

## Recommended handover order

1. Preserve the current working project folder and take a database backup.
2. Extract this ZIP into a new folder rather than merging it over the working copy.
3. Open `CMakeLists.txt` in Qt Creator, select Qt 6.12 MSVC 2022 64-bit, and configure/build.
4. Resolve all build errors before opening the app.
5. Configure `config/database.ini` locally; do not share it or place real credentials in screenshots/source control.
6. Test connection and all modules using a backed-up development database.
7. Run read-only preflight/integrity/reconciliation checks and investigate any anomalies.
8. Complete the acceptance checklist and record actual pass/fail results.
9. Only after successful testing, decide whether to promote the build to real hostel use.

## Change policy

Treat the SQL files ending in `readonly.sql` as diagnostic queries. The `*_additive.sql` files add optional tables but still require review and backup. Never run legacy destructive schema scripts against the existing database without explicit review.
