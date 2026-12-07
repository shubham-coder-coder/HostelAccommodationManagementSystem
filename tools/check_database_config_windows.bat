@echo off
setlocal EnableExtensions
set "PROJECT_DIR=%~dp0.."
set "CONFIG_DIR=%PROJECT_DIR%\config"
set "EXAMPLE=%CONFIG_DIR%\database.example.ini"
set "CONFIG=%CONFIG_DIR%\database.ini"

if not exist "%CONFIG%" (
  if not exist "%EXAMPLE%" (
    echo ERROR: Neither database.ini nor database.example.ini exists in config.
    exit /b 2
  )
  echo Creating local config/database.ini from the example...
  copy "%EXAMPLE%" "%CONFIG%" >nul
  if errorlevel 1 (
    echo ERROR: Could not copy the example configuration.
    exit /b 1
  )
  echo Edit "%CONFIG%" and set your real local database password, then run this checker again.
  exit /b 3
)

powershell -NoProfile -ExecutionPolicy Bypass -Command ^
 "$p = '%CONFIG%'; $raw = Get-Content -LiteralPath $p -Raw; " ^
 "$keys = @('host','port','database','username','password'); $vals = @{}; " ^
 "foreach ($k in $keys) { $m = [regex]::Match($raw, '(?m)^\s*' + [regex]::Escape($k) + '\s*=\s*(.*?)\s*$'); if ($m.Success) { $vals[$k] = $m.Groups[1].Value.Trim() } else { $vals[$k] = '' } }; " ^
 "$bad = @(); foreach ($k in $keys) { if ([string]::IsNullOrWhiteSpace($vals[$k])) { $bad += $k } }; " ^
 "if ($vals['password'] -eq 'REPLACE_WITH_YOUR_LOCAL_DATABASE_PASSWORD') { $bad += 'password-placeholder' }; " ^
 "$port = 0; if (-not [int]::TryParse($vals['port'], [ref]$port) -or $port -lt 1 -or $port -gt 65535) { $bad += 'port-range' }; " ^
 "if ($bad.Count -gt 0) { Write-Host ('Configuration check FAILED: ' + ($bad -join ', ')); exit 1 }; " ^
 "Write-Host 'Configuration check passed: required keys are present and port is valid.'; " ^
 "Write-Host ('Host: ' + $vals['host']); Write-Host ('Port: ' + $vals['port']); Write-Host ('Database: ' + $vals['database']); Write-Host ('Username: ' + $vals['username']); Write-Host 'Password: [hidden]'"
if errorlevel 1 (
  echo Fix the reported keys in config\database.ini. Password value is not displayed by this checker.
  exit /b 1
)
echo.
echo This checks only local INI values. It does not test MySQL connectivity or credentials.
exit /b 0
