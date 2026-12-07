# Database backup and restore upgrade

These scripts are Windows PowerShell helpers for creating a SQL backup and importing a previously created backup. They do not modify the database during backup. Restore is intentionally gated by two confirmations and can change database contents.

## 1. Locate MySQL tools

Find `mysqldump.exe` and `mysql.exe` from your MySQL Server installation. If the default paths in the scripts do not match your PC, pass `-MySqlDump` or `-MySql` explicitly.

## 2. Create a backup before upgrading

Open PowerShell in the extracted project folder:

```powershell
Set-ExecutionPolicy -Scope Process Bypass
.\tools\Backup-HostelDatabase.ps1 -MySqlDump "C:\Program Files\MySQL\MySQL Server 8.0\bin\mysqldump.exe" -Database hostel_accommodation_db -User hostel_project_app -OutputDirectory .\database-backups
```

MySQL may prompt for a password. The script does not store a password in the project. Check that the resulting `.sql` file exists and is not empty. Keep backups somewhere safe and do not commit them to Git.

## 3. Restore only when necessary

**Restoring can change or overwrite database objects. First copy the backup and test restoration on a separate test MySQL instance.** The restore helper requires `-ConfirmRestore` and the exact word `RESTORE` interactively:

```powershell
.\tools\Restore-HostelDatabase.ps1 -MySql "C:\Program Files\MySQL\MySQL Server 8.0\bin\mysql.exe" -User root -BackupFile .\database-backups\hostel_accommodation_db-YYYYMMDD-HHMMSS.sql -ConfirmRestore
```

The backup produced by `mysqldump --databases` includes database creation/use statements, so choose the target server carefully. Never restore to production just to test the script.

## Limits

- This is a safety/operations upgrade, not proof that the Qt app compiles.
- The backup account needs appropriate SELECT/SHOW VIEW/TRIGGER/EVENT/ROUTINE privileges for the objects it must export. Use a database administrator account if the configured application user lacks backup privileges.
- Test both scripts with a non-production database before relying on them.
