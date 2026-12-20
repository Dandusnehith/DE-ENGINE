$ErrorActionPreference = 'Stop'
$scriptPath = Join-Path (Split-Path $PSScriptRoot) 'tools\update.ps1'
$temp = Join-Path $env:TEMP ('de-updater-test-' + [guid]::NewGuid())
New-Item -ItemType Directory $temp | Out-Null
$originalLocal = $env:LOCALAPPDATA
$env:LOCALAPPDATA = $temp
try {
    function Invoke-RestMethod { return $global:updaterTestRelease }
    function Invoke-WebRequest { param($Uri, $OutFile, [switch]$UseBasicParsing, $TimeoutSec)
        Copy-Item -LiteralPath $global:updaterTestZip -Destination $OutFile
    }
    $source = Join-Path $temp 'source'
    New-Item -ItemType Directory "$source\Resources" -Force | Out-Null
    foreach ($name in @('DOT ENGINE HUB.exe','DOT ENGINE EDITOR.exe','DOT ENGINE UPDATER.exe','Qt6Core.dll','Resources\update.ps1')) {
        Set-Content -LiteralPath (Join-Path $source $name) -Value 'fixture only - not executable'
    }
    $manifest = Get-ChildItem $source -Recurse -File | ForEach-Object {
        [pscustomobject]@{Path=$_.FullName.Substring($source.Length+1);SHA256=(Get-FileHash $_.FullName).Hash}
    }
    $manifest | Export-Csv "$source\BUILD-MANIFEST.csv" -NoTypeInformation
    $script:zip = Join-Path $temp 'fixture.zip'
    Compress-Archive "$source\*" $script:zip
    $global:updaterTestZip = $script:zip
    $asset = @{name='DE-ENGINE-Windows-x64-updater.zip';state='uploaded';id=123;
        digest=('sha256:'+(Get-FileHash $script:zip).Hash);
        browser_download_url='https://github.com/Dandusnehith/DE-ENGINE/releases/download/v0.3.0/DE-ENGINE-Windows-x64-updater.zip'}
    $global:updaterTestRelease = @{assets=@($asset)}
    $result = & $scriptPath -Installed $source
    if (!(Test-Path "$result\complete.txt")) { throw 'Valid staged install failed' }
    $result2 = & $scriptPath -Installed $source
    if ($result2 -ne $result) { throw 'Existing verified release not reused' }
    Set-Content -LiteralPath "$result\DOT ENGINE EDITOR.exe" -Value 'damaged fixture'
    $rejected = $false
    try { & $scriptPath -Installed $source } catch { $rejected = $true }
    if (!$rejected) { throw 'Damaged cached installation accepted' }
    $asset.id = 124
    $asset.digest = 'sha256:' + ('0' * 64)
    $rejected = $false
    try { & $scriptPath -Installed $source } catch { $rejected = $true }
    if (!$rejected) { throw 'Invalid checksum accepted' }
    $asset.digest = 'invalid'
    $rejected = $false
    try { & $scriptPath -Installed $source } catch { $rejected = $true }
    if (!$rejected) { throw 'Missing checksum accepted' }
    $global:updaterTestZip = Join-Path $temp 'unsafe.zip'
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $archive = [IO.Compression.ZipFile]::Open($global:updaterTestZip, 'Create')
    try { $null = $archive.CreateEntry('../escape.exe') } finally { $archive.Dispose() }
    $asset.digest = 'sha256:' + (Get-FileHash $global:updaterTestZip).Hash
    $rejected = $false
    try { & $scriptPath -Installed $source } catch { $rejected = $true }
    if (!$rejected) { throw 'Archive traversal accepted' }
    if (!(Test-Path "$source\DOT ENGINE HUB.exe")) { throw 'Original installation changed' }
    Write-Output 'PASS: staged install, cached release, damaged cache/checksum/traversal rejection, original preserved'
} finally { $env:LOCALAPPDATA = $originalLocal }