[CmdletBinding()]
param(
    [string]$OutputPath
)

$ErrorActionPreference = 'Stop'
$projectRoot = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
if ([string]::IsNullOrWhiteSpace($OutputPath)) {
    $OutputPath = Join-Path (Split-Path -Parent $projectRoot) 'HostelAccommodationManagementSystem-complete-source.zip'
}
$outputFullPath = [System.IO.Path]::GetFullPath($OutputPath)
$stageRoot = Join-Path ([System.IO.Path]::GetTempPath()) ('hostel-source-' + [guid]::NewGuid().ToString('N'))

try {
    New-Item -ItemType Directory -Path $stageRoot | Out-Null
    $excludedDirectoryPattern = '(^|[\\/])(\.git|\.qtcreator|build|bin|out|database-backups|cmake-build-[^\\/]+)([\\/]|$)'
    $excludedFileNames = @('database.ini', 'CMakeUserPresets.json')
    $excludedExtensions = @('.exe', '.dll', '.pdb', '.obj', '.o', '.lib', '.a', '.so', '.dylib')

    Get-ChildItem -LiteralPath $projectRoot -File -Recurse -Force | ForEach-Object {
        $rootUri = [Uri]($projectRoot.TrimEnd('\') + '\')
        $relativePath = [Uri]::UnescapeDataString($rootUri.MakeRelativeUri([Uri]$_.FullName).ToString()).Replace('/', '\')
        if ($relativePath -match $excludedDirectoryPattern) { return }
        if ($excludedFileNames -contains $_.Name) { return }
        if ($excludedExtensions -contains $_.Extension.ToLowerInvariant()) { return }
        $destination = Join-Path $stageRoot $relativePath
        $destinationDirectory = Split-Path -Parent $destination
        New-Item -ItemType Directory -Path $destinationDirectory -Force | Out-Null
        Copy-Item -LiteralPath $_.FullName -Destination $destination
    }

    $outputDirectory = Split-Path -Parent $outputFullPath
    New-Item -ItemType Directory -Path $outputDirectory -Force | Out-Null
    if (Test-Path -LiteralPath $outputFullPath) { Remove-Item -LiteralPath $outputFullPath -Force }
    Compress-Archive -Path (Join-Path $stageRoot '*') -DestinationPath $outputFullPath -CompressionLevel Optimal
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $archive = [System.IO.Compression.ZipFile]::OpenRead($outputFullPath)
    try {
        $entryNames = @($archive.Entries | ForEach-Object { $_.FullName })
        if ($entryNames -notcontains 'README.md' -or $entryNames -notcontains 'MASTER_UPGRADE_CHECKLIST.md') {
            throw 'Archive validation failed: expected project documentation is missing.'
        }
        if ($entryNames -contains 'config/database.ini' -or ($entryNames | Where-Object { $_ -match '(^|/)(build|bin|\.git|\.qtcreator)/' })) {
            throw 'Archive validation failed: local credentials or generated files were included.'
        }
        Write-Output "Created and validated source archive: $outputFullPath"
        Write-Output "Included files: $($entryNames.Count)"
    } finally {
        $archive.Dispose()
    }
} finally {
    if (Test-Path -LiteralPath $stageRoot) { Remove-Item -LiteralPath $stageRoot -Recurse -Force }
}
