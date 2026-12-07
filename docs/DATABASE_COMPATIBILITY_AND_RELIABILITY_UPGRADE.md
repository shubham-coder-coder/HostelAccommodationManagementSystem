# Upgrade 2 — Database Compatibility and Reliability

## Purpose
This upgrade adds a safe, read-only compatibility preflight and a review workflow for the existing MySQL schema. It is designed to help identify schema drift before changing data. It does not claim that the application has been compiled or that the live database has been verified.

## Important safety rules
- Use the existing `hostel_accommodation_db` unless you intentionally configure another database.
- Do **not** run the legacy `database/schema.sql` against existing data: older copies may drop tables or target a different schema/column naming convention.
- Do not apply automatic fixes based only on a diagnostic query. Review results and take a backup first.
- Do not share `config/database.ini`, passwords, or connection strings containing secrets.

## Steps
1. Make a database backup using the supplied Windows backup helper. Confirm the backup file exists and is non-empty.
2. Open MySQL Workbench or the MySQL command line and explicitly select the intended schema:
   `USE hostel_accommodation_db;`
3. Run `database/database_compatibility_preflight_readonly.sql`.
4. Save the output locally and compare table/column names and types against the SQL statements used by the app.
5. Run `database/preflight_schema_readonly.sql` and `database/integrity_diagnostics_readonly.sql` only after checking their documented column assumptions. If a referenced column is absent, stop rather than improvising a destructive change.
6. Investigate duplicate active allocations, room occupancy mismatches, missing foreign keys, and orphan rows. Record the intended correction plan before changing anything.
7. After a reviewed repair on a backup/test copy, run the diagnostics again and verify that the expected rows are resolved.
8. Launch the application and test connection, student/room listing, allocation, vacating, and payment workflows. These runtime checks are still required.

## What this upgrade adds
- `database/database_compatibility_preflight_readonly.sql`: reports the selected schema, tables, columns, foreign keys, and indexes from `INFORMATION_SCHEMA` without modifying data.
- This workflow document, with cautions about schema drift and non-destructive verification.

## Known limits
The SQL preflight is intentionally generic. It does not prove that all required columns exist, that the application compiles, or that a query is semantically correct. The current project has had schema-version differences; any migration or repair must be based on the actual preflight output and a verified backup. No automatic database repair is performed by this upgrade.
