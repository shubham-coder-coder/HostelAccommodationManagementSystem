# Upgrade 8 — Database Backup and Restore Verification

This package carries forward prior project files and adds a cautious backup/restore procedure, test checklist, and Windows helper scripts.

## Important
These scripts are templates and have not been run against your machine or database. They do not include credentials. Do not consider a backup verified until the restore has been tested successfully in a separate test schema and the data has been reconciled.

## Recommended workflow
1. Stop application writes or use a consistent backup method suitable for your database.
2. Create a backup file outside the project directory, with restricted file permissions.
3. Check that the backup file exists and is non-empty.
4. Restore into a separate test schema, never over the live schema during a routine test.
5. Run row-count and key-total comparisons on important tables.
6. Test application login and representative read-only workflows against the restored test schema.
7. Record the backup time, file path, restore result, reviewer, and any failures.

## Credential handling
The helper expects MySQL credentials to be supplied securely at runtime through environment variables. It never writes a password into the command line arguments or the project files. Avoid storing secrets in scripts, source control, logs, or shared ZIP archives. Environment variables may still be visible to sufficiently privileged local processes; use an approved secret manager where available.

## Compatibility
MySQL client utilities (`mysqldump.exe`, `mysql.exe`) must be installed and available or their paths set in the helper script. Check the generated SQL before restoring. The script uses a database name argument; confirm it is the intended test schema before running.
