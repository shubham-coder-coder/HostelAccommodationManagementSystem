# Database recovery for this project

The existing local database has been modified by several failed foreign-key repair attempts. The normal `schema.sql` uses `CREATE TABLE IF NOT EXISTS`, so it will not replace a malformed table that already exists.

Use `database/legacy/rebuild_schema_clean.sql.disabled` (rename without .disabled) only if you are willing to recreate the application tables from scratch. It drops the app tables and temporary diagnostic tables, then recreates the schema with matching BIGINT UNSIGNED foreign-key types. This deletes existing app-table data. Back up first if any data matters.

After the schema completes successfully, run `seed.sql` once for demonstration data. Do not run seed.sql repeatedly; it inserts fixed IDs and will cause duplicate-key errors.

The local `config/database.ini` is intentionally not included in this archive. Copy `config/database.example.ini` to `config/database.ini` and fill in the local password yourself. Never share the real password.
