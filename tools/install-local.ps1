param(
    [Parameter(Mandatory=$true)][string]$Build,
    [Parameter(Mandatory=$true)][string]$Destination,
    [Parameter(Mandatory=$true)][string]$Licenses,
    [string]$Version = 'development'
)
$ErrorActionPreference = 'Stop'
$bin = Join-Path $Build 'bin'
$files = @('DOT ENGINE HUB.exe', 'DOT ENGINE EDITOR.exe', 'DOT ENGINE UPDATER.exe', 'Qt6Core.dll', 'Qt6Gui.dll',
    'Qt6Sql.dll', 'Qt6Widgets.dll', 'SDL3.dll', 'libgcc_s_seh-1.dll',
    'libstdc++-6.dll', 'libwinpthread-1.dll', 'qt.conf')
$directories = @('platforms', 'imageformats', 'sqldrivers', 'Player', 'Resources')
foreach ($name in ($files + $directories)) {
    if (!(Test-Path -LiteralPath (Join-Path $bin $name))) { throw "Missing build input: $name" }
}
if (!(Test-Path -LiteralPath (Join-Path $Licenses 'Qt-LGPL.txt'))) {
    throw 'Supply the complete third-party Licenses directory from a packaged build.'
}
if (Test-Path -LiteralPath $Destination) {
    if (!(Test-Path -LiteralPath $Destination -PathType Container) -or
        @(Get-ChildItem -LiteralPath $Destination -Force).Count -gt 0) {
        throw 'Destination is not an empty folder. Choose a new folder to preserve existing builds and projects.'
    }
} else {
    New-Item -ItemType Directory -Path $Destination | Out-Null
}
foreach ($name in $files) { Copy-Item -LiteralPath (Join-Path $bin $name) -Destination $Destination }
foreach ($name in $directories) {
    Copy-Item -LiteralPath (Join-Path $bin $name) -Destination $Destination -Recurse
}
Copy-Item -LiteralPath $Licenses -Destination (Join-Path $Destination 'Licenses') -Recurse
$manifest = foreach ($file in Get-ChildItem -LiteralPath $Destination -Recurse -File) {
    $relative = $file.FullName.Substring($Destination.TrimEnd('\').Length + 1)
    if ($files -contains $relative -or $directories -contains $relative.Split('\')[0]) {
        $source = Join-Path $bin $relative
        if ((Get-FileHash -LiteralPath $source).Hash -ne (Get-FileHash -LiteralPath $file.FullName).Hash) {
            throw "Copy verification failed: $relative"
        }
    }
    [pscustomobject]@{ Path = $relative; Bytes = $file.Length; SHA256 = (Get-FileHash -LiteralPath $file.FullName).Hash }
}
$manifest | Export-Csv -LiteralPath (Join-Path $Destination 'BUILD-MANIFEST.csv') -NoTypeInformation
@'
DE ENGINE - local development build

Start DOT ENGINE HUB.exe to create or open a 2D project.
Keep this complete folder together: DLLs, Player, Resources and plugins are required.
Save your projects outside this application folder.
This is a development build, not a new numbered public release.
BUILD-MANIFEST.csv records the copied files and SHA-256 checksums.
'@ | Set-Content -LiteralPath (Join-Path $Destination 'START-HERE.txt')
Set-Content -LiteralPath (Join-Path $Destination 'BUILD-VERSION.txt') -Value $Version
Write-Output "Verified runnable bundle copied to $Destination"