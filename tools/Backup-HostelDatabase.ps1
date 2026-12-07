[CmdletBinding()]
param(
  [string]$MySqlDump = "C:\Program Files\MySQL\MySQL Server 8.0\bin\mysqldump.exe",
  [string]$HostName = "127.0.0.1",
  [int]$Port = 3306,
  [string]$Database = "hostel_accommodation_db",
  [string]$User = "hostel_project_app",
  [string]$OutputDirectory = ".\database-backups"
)
$ErrorActionPreference = 'Stop'
if (-not (Test-Path -LiteralPath $MySqlDump -PathType Leaf)) {
  throw "mysqldump.exe not found at '$MySqlDump'. Pass -MySqlDump with the correct path."
}
if ($Database -notmatch '^[A-Za-z0-9_]+$') { throw 'Database name contains unsupported characters.' }
New-Item -ItemType Directory -Force -Path $OutputDirectory | Out-Null
$stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
$outFile = Join-Path (Resolve-Path $OutputDirectory) "$Database-$stamp.sql"
Write-Host "Backing up '$Database' on $HostName`:$Port to:`n$outFile"
Write-Host 'MySQL may prompt for your password. The password is not stored in this script.'
# Use an argument list and let mysqldump prompt securely; do not put passwords on the command line.
$argsList = @('--host', $HostName, '--port', "$Port", '--user', $User, '--single-transaction', '--routines', '--triggers', '--events', '--hex-blob', '--default-character-set=utf8mb4', '--databases', $Database, '--result-file', $outFile)
$p = Start-Process -FilePath $MySqlDump -ArgumentList $argsList -Wait -PassThru -NoNewWindow
if ($p.ExitCode -ne 0 -or -not (Test-Path -LiteralPath $outFile) -or (Get-Item -LiteralPath $outFile).Length -eq 0) {
  Remove-Item -LiteralPath $outFile -Force -ErrorAction SilentlyContinue
  throw "Backup failed (exit code $($p.ExitCode)). Check MySQL credentials and permissions."
}
# Save a SHA-256 sidecar so the backup can be checked before restore or archiving.
$hash = (Get-FileHash -LiteralPath $outFile -Algorithm SHA256).Hash.ToLowerInvariant()
$manifest = "$outFile.sha256"
Set-Content -LiteralPath $manifest -Encoding ASCII -Value "$hash  $(Split-Path -Leaf $outFile)"
Write-Host "Backup completed: $outFile" -ForegroundColor Green
Write-Host "SHA-256 manifest: $manifest"
