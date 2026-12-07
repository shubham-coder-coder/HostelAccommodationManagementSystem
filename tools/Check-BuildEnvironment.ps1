$ErrorActionPreference = 'Continue'
Write-Host 'Hostel Accommodation Management System - build preflight' -ForegroundColor Cyan
Write-Host ('Project folder: ' + (Resolve-Path (Join-Path $PSScriptRoot '..')).Path)
$root = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$checks = @(
    @{ Name='CMakeLists.txt'; Path=(Join-Path $root 'CMakeLists.txt') },
    @{ Name='Qt application entry point'; Path=(Join-Path $root 'src\main.cpp') },
    @{ Name='Main window source'; Path=(Join-Path $root 'src\ui\StarterWindow.cpp') },
    @{ Name='Database manager source'; Path=(Join-Path $root 'src\database\DatabaseManager.cpp') },
    @{ Name='Example database config'; Path=(Join-Path $root 'config\database.example.ini') }
)
$failed = $false
foreach ($item in $checks) {
    if (Test-Path $item.Path) { Write-Host ('[OK]   ' + $item.Name) -ForegroundColor Green }
    else { Write-Host ('[MISS] ' + $item.Name + ': ' + $item.Path) -ForegroundColor Red; $failed = $true }
}
$cmake = Get-Command cmake -ErrorAction SilentlyContinue
if ($cmake) { Write-Host ('[OK]   CMake: ' + $cmake.Source) -ForegroundColor Green; & cmake --version | Select-Object -First 1 }
else { Write-Host '[MISS] CMake not found on PATH. Qt Creator may still have a bundled CMake.' -ForegroundColor Yellow }
$ini = Join-Path $root 'config\database.ini'
if (Test-Path $ini) {
    Write-Host '[OK]   Local database.ini exists (credentials are not displayed).' -ForegroundColor Green
} else {
    Write-Host '[INFO] config\database.ini is missing. Copy config\database.example.ini to config\database.ini and fill in local settings.' -ForegroundColor Yellow
}
Write-Host ''
Write-Host 'This preflight does not connect to MySQL or modify the database.'
if ($failed) { exit 1 } else { exit 0 }
