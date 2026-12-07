[CmdletBinding()]
param(
  [Parameter(Mandatory=$true)][string]$BackupFile,
  [string]$ManifestFile = ''
)
$ErrorActionPreference = 'Stop'
if (-not (Test-Path -LiteralPath $BackupFile -PathType Leaf)) { throw "Backup file not found: $BackupFile" }
$file = (Resolve-Path -LiteralPath $BackupFile).Path
$info = Get-Item -LiteralPath $file
if ($info.Length -le 0) { throw 'Backup file is empty.' }
# A basic structural sanity check only; this does not prove that MySQL can restore it.
$reader = [System.IO.StreamReader]::new($file, [System.Text.Encoding]::UTF8, $true)
try {
  $firstLines = @()
  for ($i = 0; $i -lt 80 -and -not $reader.EndOfStream; $i++) { $firstLines += $reader.ReadLine() }
} finally { $reader.Dispose() }
if (($firstLines -join "`n") -notmatch '(?i)(MySQL dump|MariaDB dump|CREATE DATABASE|-- Current Database)') {
  throw 'The file does not look like a standard mysqldump SQL export. Review it manually.'
}
$hash = (Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash.ToLowerInvariant()
if ([string]::IsNullOrWhiteSpace($ManifestFile)) { $ManifestFile = "$file.sha256" }
if (Test-Path -LiteralPath $ManifestFile -PathType Leaf) {
  $line = (Get-Content -LiteralPath $ManifestFile -TotalCount 1).Trim()
  if ($line -notmatch '^([0-9a-fA-F]{64})\s+') { throw "Malformed SHA-256 manifest: $ManifestFile" }
  $expected = $Matches[1].ToLowerInvariant()
  if ($expected -ne $hash) { throw 'SHA-256 mismatch. The backup may have changed or become corrupted.' }
  Write-Host 'SHA-256 matches the manifest.' -ForegroundColor Green
} else {
  Write-Warning "No SHA-256 manifest found at '$ManifestFile'. Structural checks passed, but integrity against an earlier hash cannot be confirmed."
}
Write-Host "Backup file: $file"
Write-Host "Size: $($info.Length) bytes"
Write-Host "SHA-256: $hash"
Write-Host 'Basic checks passed. This does NOT prove that the SQL dump can be restored; test it on a separate database/server.' -ForegroundColor Yellow
