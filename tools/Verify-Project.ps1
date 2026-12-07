$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$cmake = Join-Path $root 'CMakeLists.txt'
$required = @(
  'CMakeLists.txt',
  'README.md',
  'config/database.example.ini',
  'include/database/DatabaseConfig.h',
  'include/database/DatabaseManager.h',
  'include/ui/StarterWindow.h',
  'src/main.cpp',
  'src/database/DatabaseConfig.cpp',
  'src/database/DatabaseManager.cpp',
  'src/ui/StarterWindow.cpp',
  'database/inspect_schema_readonly.sql',
  'tests/password_hasher_tests.cpp',
  'tools/Backup-HostelDatabase.ps1',
  'tools/Restore-HostelDatabase.ps1'
)
$failed = $false
Write-Host 'Hostel Management System - read-only project preflight' -ForegroundColor Cyan
foreach ($relative in $required) {
  $path = Join-Path $root $relative
  if (Test-Path -LiteralPath $path -PathType Leaf) {
    Write-Host "[OK]      $relative"
  } else {
    Write-Host "[MISSING] $relative" -ForegroundColor Red
    $failed = $true
  }
}
if (Test-Path -LiteralPath $cmake -PathType Leaf) {
  $cmakeText = Get-Content -LiteralPath $cmake -Raw
  $sourceRefs = [regex]::Matches($cmakeText, '(?m)^\s+(src/[^\s\)]+|include/[^\s\)]+)') | ForEach-Object { $_.Groups[1].Value }
  foreach ($relative in $sourceRefs) {
    if (-not (Test-Path -LiteralPath (Join-Path $root $relative) -PathType Leaf)) {
      Write-Host "[CMAKE REF MISSING] $relative" -ForegroundColor Red
      $failed = $true
    }
  }
  if ($cmakeText -notmatch 'find_package\(Qt6') { Write-Host '[WARN] Qt6 is not declared in CMakeLists.txt' -ForegroundColor Yellow }
  if ($cmakeText -notmatch 'find_package\(mysql-concpp') { Write-Host '[WARN] mysql-concpp package is not declared in CMakeLists.txt' -ForegroundColor Yellow }
}
$config = Join-Path $root 'config/database.example.ini'
if (Test-Path -LiteralPath $config) {
  $cfgText = Get-Content -LiteralPath $config -Raw
  if ($cfgText -match '(?im)^\s*password\s*=\s*[^\s#;]+') {
    Write-Host '[WARN] Example config appears to contain a non-empty password. Review before sharing.' -ForegroundColor Yellow
  }
}
if ($failed) {
  Write-Host 'Preflight FAILED. Fix missing files before opening/building in Qt Creator.' -ForegroundColor Red
  exit 1
}
Write-Host 'Preflight PASSED for file presence and CMake source references.' -ForegroundColor Green
Write-Host 'This does not compile the application or connect to MySQL.' -ForegroundColor Yellow
