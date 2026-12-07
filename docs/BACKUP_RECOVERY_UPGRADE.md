# Upgrade 20 — Database backup verification and recovery safety

This upgrade strengthens the existing Windows PowerShell backup workflow. It does not change application tables or perform automatic database migrations.

## What's included

- `tools/Backup-HostelDatabase.ps1` now writes a SHA-256 sidecar (`.sql.sha256`) after a successful non-empty dump.
- `tools/Verify-HostelBackup.ps1` checks that the SQL file exists, is non-empty, resembles a `mysqldump` export, and—when a sidecar exists—matches its SHA-256 hash.
- Existing restore workflow remains explicitly gated; restoration can alter database contents and should first be rehearsed on a disposable test schema/server.

## Workflow

```powershell
.\tools\Backup-HostelDatabase.ps1 -MySqlDump "C:\Program Files\MySQL\MySQL Server 8.0\bin\mysqldump.exe" -Database hostel_accommodation_db -User hostel_project_app -OutputDirectory .\database-backups
.\tools\Verify-HostelBackup.ps1 -BackupFile .\database-backups\hostel_accommodation_db-YYYYMMDD-HHMMSS.sql
```

Use the actual timestamped filename produced by the backup script. Keep both the `.sql` and `.sql.sha256` files together. Store a second copy on a separate drive or trusted backup location. The app's database credentials are not embedded in these scripts; MySQL may prompt for the password.

## Important limitations

- SHA-256 confirms the file has not changed relative to its manifest; it does not prove that the dump is logically complete or restorable.
- If a manifest is missing, the verifier reports a warning and performs only basic structural checks.
- Always perform a test restore to a separate database/server before trusting a backup for disaster recovery. Do not test restore against production data.
- The scripts were inspected as source files and packaged, but were not executed against the user's Windows/MySQL installation here.
