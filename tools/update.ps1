param([Parameter(Mandatory=$true)][string]$Installed)
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
function Test-Bundle([string]$Directory) {
    foreach ($name in @('DOT ENGINE HUB.exe','DOT ENGINE EDITOR.exe','DOT ENGINE UPDATER.exe','Qt6Core.dll','Resources\update.ps1','BUILD-MANIFEST.csv')) {
        if (!(Test-Path -LiteralPath (Join-Path $Directory $name) -PathType Leaf)) { throw "Incomplete bundle: $name" }
    }
    $entries = @(Import-Csv -LiteralPath "$Directory\BUILD-MANIFEST.csv")
    if ($entries.Count -lt 5) { throw 'Incomplete manifest.' }
    $seen = @{}
    foreach ($entry in $entries) {
        $name = $entry.Path.Replace('\','/')
        if (!$name -or $name.StartsWith('/') -or $name.Contains(':') -or $name.Split('/') -contains '..' -or $seen.ContainsKey($name)) { throw 'Unsafe or duplicate manifest path.' }
        if ($entry.SHA256 -notmatch '^[a-fA-F0-9]{64}$') { throw 'Invalid manifest checksum.' }
        $seen[$name] = $true
        if ((Get-FileHash -LiteralPath (Join-Path $Directory $entry.Path)).Hash -ne $entry.SHA256) { throw "Installed checksum mismatch: $name" }
    }
    foreach ($name in @('DOT ENGINE HUB.exe','DOT ENGINE EDITOR.exe','DOT ENGINE UPDATER.exe','Qt6Core.dll','Resources/update.ps1')) {
        if (!$seen.ContainsKey($name)) { throw "Manifest omits required file: $name" }
    }
}
[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
$check = [DateTimeOffset]::UtcNow.ToUnixTimeSeconds()
$release = Invoke-RestMethod "https://api.github.com/repos/Dandusnehith/DE-ENGINE/releases/latest?check=$check" -Headers @{'User-Agent'='DE-ENGINE-Updater';'Cache-Control'='no-cache'} -TimeoutSec 20
$asset = @($release.assets | Where-Object { $_.name -eq 'DE-ENGINE-Windows-x64-updater.zip' -and $_.state -eq 'uploaded' })
if ($asset.Count -ne 1) { Write-Output $Installed; exit 0 }
$asset = $asset[0]
if ($asset.digest -notmatch '^sha256:([a-fA-F0-9]{64})$') { throw 'Release has no valid SHA-256 digest.' }
$hash = $Matches[1]
if ($asset.browser_download_url -notmatch '^https://github\.com/Dandusnehith/DE-ENGINE/releases/download/[^/]+/DE-ENGINE-Windows-x64-updater\.zip$') { throw 'Unexpected release download URL.' }
$root = Join-Path $env:LOCALAPPDATA 'DE ENGINE\Updates'
$target = Join-Path $root ([string][long]$asset.id)
if ((Test-Path "$target\complete.txt") -and (Test-Path "$target\DOT ENGINE HUB.exe")) {
    if ((Get-Content -LiteralPath "$target\complete.txt" -Raw).Trim() -ne $hash) { throw 'Cached release identity mismatch.' }
    Test-Bundle $target
    Write-Output $target; exit 0
}
New-Item -ItemType Directory -Force $root | Out-Null
# A unique staging directory is never used as a live installation.
$stage = Join-Path $root ([guid]::NewGuid().ToString())
New-Item -ItemType Directory $stage | Out-Null
$zip = Join-Path $stage 'download.zip'
Invoke-WebRequest $asset.browser_download_url -OutFile $zip -UseBasicParsing -TimeoutSec 180
if ((Get-FileHash -LiteralPath $zip -Algorithm SHA256).Hash -ne $hash) { throw 'Download checksum mismatch.' }
Add-Type -AssemblyName System.IO.Compression.FileSystem
$archive = [IO.Compression.ZipFile]::OpenRead($zip)
try {
    $size = 0L
    foreach ($entry in $archive.Entries) {
        $name = $entry.FullName.Replace('\','/')
        if ($name.StartsWith('/') -or $name.Contains(':') -or $name.Split('/') -contains '..') { throw 'Unsafe archive path.' }
        $size += $entry.Length
        if ($size -gt 2GB -or $archive.Entries.Count -gt 30000) { throw 'Archive exceeds installation limits.' }
    }
} finally { $archive.Dispose() }
$bundle = Join-Path $stage 'bundle'
Expand-Archive -LiteralPath $zip -DestinationPath $bundle
Test-Bundle $bundle
# Never overwrite an incomplete destination or delete the previous installation.
if (Test-Path -LiteralPath $target) { throw 'An incomplete installation exists; use the installed Hub.' }
Move-Item -LiteralPath $bundle -Destination $target
Set-Content -LiteralPath "$target\complete.txt" -Value $hash
Write-Output $target