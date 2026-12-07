# Database preflight upgrade

## Purpose
This is a **read-only** first-pass inspection of the database selected in your SQL client. It reports which expected module tables exist, their actual column names/types, constraints, and row counts. It does not create, alter, or delete tables or records.

## How to use
1. Back up the database before any schema repair.
2. Connect your SQL client to `hostel_accommodation_db` (or the intended database).
3. Open `database/preflight_schema_readonly.sql`.
4. Run the script as a whole only after selecting the correct schema.
5. Check the results against `docs/feature_tables.md` and the SQL queries in `src/ui/StarterWindow.cpp`.
6. If a row-count query errors because a table is absent, note the missing table; do not run a destructive legacy schema file to “fix” it.

## Important
- The result describes your current database; it does not automatically repair mismatches.
- Existing installations may have different optional columns or table names. Resolve those differences deliberately before running the application.
- This upgrade has not been executed against your local MySQL instance. The C++ application has not been compiled or live-tested as part of this package.
