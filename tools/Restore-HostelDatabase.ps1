[CmdletBinding()]
param(
  [string]$MySql = "C:\Program Files\MySQL\MySQL Server 8.0\bin\mysql.exe",
  [string]$HostName = "127.0.0.1",
  [int]$Port = 3306,
  [string]$User = "root",
  [Parameter(Mandatory=$true)][string]$BackupFile,
  [switch]$ConfirmRestore
)
$ErrorActionPreference = 'Stop'
if (-not $ConfirmRestore) { throw 'Restore is destructive. Re-run with -ConfirmRestore only after verifying the backup and target server.' }
if (-not (Test-Path -LiteralPath $MySql -PathType Leaf)) { throw "mysql.exe not found at '$MySql'. Pass -MySql with the correct path." }
if (-not (Test-Path -LiteralPath $BackupFile -PathType Leaf)) { throw "Backup file not found: $BackupFile" }
$file = (Resolve-Path -LiteralPath $BackupFile).Path
$confirmation = Read-Host "Type RESTORE to import '$file' into the MySQL server at $HostName`:$Port"
if ($confirmation -cne 'RESTORE') { throw 'Restore cancelled.' }
Write-Host 'MySQL may prompt for your password. This import can change or replace database objects; use only a trusted backup.' -ForegroundColor Yellow
$argsList = @('--host', $HostName, '--port', "$Port", '--user', $User, '--default-character-set=utf8mb4', '--execute', "source $($file -replace '\\','/')")
$p = Start-Process -FilePath $MySql -ArgumentList $argsList -Wait -PassThru -NoNewWindow
if ($p.ExitCode -ne 0) { throw "Restore failed (exit code $($p.ExitCode)). Review MySQL output and restore to a test instance first." }
Write-Host 'Restore command completed.' -ForegroundColor Green
