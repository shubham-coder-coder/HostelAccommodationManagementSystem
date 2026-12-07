# Windows database backup and restore helpers

Two optional scripts are included:
- `tools/backup_database_windows.bat`
- `tools/restore_database_windows.bat`

They assume the MySQL client tools (`mysqldump.exe`, `mysql.exe`) are on `PATH`, server is `127.0.0.1:3306`, database is `hostel_accommodation_db`, and user is `hostel_project_app`. Edit the script if your local configuration differs. The scripts prompt for the MySQL password; do not put passwords in these files.

## Backup

1. Close the application or stop other writers if you need a quiet backup.
2. Open Command Prompt from the project folder.
3. Run `tools\backup_database_windows.bat`.
4. The script creates a timestamped `.sql` file in `backups\` and checks that it is non-empty.
5. Copy the backup to protected storage. A local backup on the same disk is not enough protection.
6. Test restoration into a separate disposable database or instance before depending on the backup.

The script uses `--single-transaction`; this is consistent for transactional InnoDB tables, but it is not a guarantee of a fully application-consistent snapshot if non-transactional tables or concurrent DDL are involved. The account may not have privileges for routines, triggers, or events; if so, inspect the error and adjust the options deliberately rather than silently ignoring it.

## Restore

**Restore can overwrite or alter data.** Do not run it against the only live database as a test.

1. Inspect the SQL dump and determine its database statements.
2. Prefer restore to a separate disposable database/server first.
3. Run `tools\restore_database_windows.bat "C:\path\to\backup.sql"`.
4. Type `RESTORE` only after verifying the intended target.
5. Validate table counts, schema, and representative records before using the restored database.

The restore script imports the dump as-is; it does not remap database names to a different target. The application account may not have sufficient restore privileges. For a controlled recovery, use an authorized DBA account and a deliberately chosen target.

These are convenience scripts, not proof of a successful backup/restore. Compilation and live database tests remain pending.
