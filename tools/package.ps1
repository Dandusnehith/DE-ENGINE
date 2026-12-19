param([string]$Build="$env:TEMP\opencode\dot-build",[string]$Qt="C:\Qt",[string]$Compiler="$env:TEMP\opencode\dot-inno\ISCC.exe")
$ErrorActionPreference="Stop"
$repo=Split-Path $PSScriptRoot
$release=Join-Path $repo "DOT_ENGINE_RELEASE"
$apps="$release\Applications"
$source="$release\Source\Complete Engine Source"
$bin="$Build\bin"
$legal="$apps\Licenses"
function Folder([string]$p) {New-Item -ItemType Directory -Force $p | Out-Null}
function Tree([string]$from,[string]$to) {
    Folder $to
    Copy-Item "$from\*" $to -Recurse -Force
}
Folder $legal
Folder $source
foreach($item in @("DOT ENGINE HUB.exe","DOT ENGINE EDITOR.exe","Qt6Core.dll","Qt6Sql.dll","Qt6Gui.dll","Qt6Widgets.dll","SDL3.dll","libgcc_s_seh-1.dll","libwinpthread-1.dll","libstdc++-6.dll","qt.conf")){
    Copy-Item "$bin\$item" $apps -Force
}
foreach($dir in @("platforms","sqldrivers","imageformats","Player","Resources")){
    Tree "$bin\$dir" "$apps\$dir"
}
Copy-Item "$repo\docs\Manual.html" "$apps\Resources" -Force
Copy-Item "$repo\tools\README.txt" $apps -Force
Copy-Item "$repo\LICENSES.md" $legal -Force
Copy-Item "$Build\_deps\box-src\LICENSE" "$legal\Box2D.txt" -Force
Copy-Item "$Build\_deps\sdl-src\LICENSE.txt" "$legal\SDL.txt" -Force
Copy-Item "$Build\_deps\lua-src\doc\readme.html" "$legal\Lua.html" -Force
Copy-Item "$Qt\Tools\mingw1510_64\licenses\gcc\COPYING*" $legal -Force
Copy-Item "$Qt\Tools\mingw1510_64\licenses\winpthreads\COPYING" "$legal\winpthreads.txt" -Force
Copy-Item "$Qt\Tools\mingw1510_64\licenses\mingw-w64\COPYING.MinGW*" $legal -Force
$lgpl="$Build\Qt-LGPL.txt"
if(!(Test-Path $lgpl)){
    curl.exe -fsSL https://raw.githubusercontent.com/qt/qtbase/v6.12.1/LICENSES/LGPL-3.0-only.txt -o $lgpl
}
if((Get-FileHash $lgpl).Hash -ne "DA7EABB7BAFDF7D3AE5E9F223AA5BDC1EECE45AC569DC21B3B037520B4464768"){throw "Qt LGPL hash mismatch"}
Copy-Item $lgpl $legal -Force
$qtSource=Join-Path (Split-Path $Build) "dot-qtbase.tar.gz"
if(!(Test-Path $qtSource)){
    curl.exe -fsSL https://codeload.github.com/qt/qtbase/tar.gz/refs/tags/v6.12.1 -o $qtSource
}
python "$PSScriptRoot\notices.py" "$Qt\6.12.1\mingw_64\sbom\qtbase-6.12.1.spdx.json" $qtSource "$legal\Qt-Third-Party.txt"
if($LASTEXITCODE){throw "Qt notices failed"}
Tree $legal "$bin\Licenses"
Tree "$apps\Player" "$release\Runtime\Core"
Folder "$release\Runtime\Libraries"
Copy-Item "$apps\*.dll" "$release\Runtime\Libraries" -Exclude Qt6Widgets.dll -Force
Tree "$apps\platforms" "$release\Runtime\Libraries\platforms"
Tree "$apps\imageformats" "$release\Runtime\Libraries\imageformats"
Tree "$apps\Licenses" "$release\Runtime\Resources\Licenses"
Tree "$repo\templates" "$release\Templates"
foreach($mode in @("flow","lua")){
    $sample=if($mode -eq "flow"){"Sunfall Relay"}else{"Sunfall Lua"}
    if(!(Test-Path "$release\Examples\Platformer\$sample")){
        & "$bin\publish_tests.exe" $mode --examples "$release\Examples\Platformer"
        if($LASTEXITCODE){throw "Sample game verification failed: $sample"}
    }
}
foreach($game in @("Mosslight Post","Vesper Run","Orbit Warden")){
    $sample=$game
    if(!(Test-Path "$release\Examples\$game\$sample")){
        & "$bin\publish_tests.exe" lua --examples "$release\Examples\$game"
        if($LASTEXITCODE){throw "Sample game verification failed: $sample"}
    }
}
Tree "$repo\docs" "$release\Documentation\User Manual"
Copy-Item "$repo\tools\dot.png" "$release\Documentation\User Manual" -Force
Folder "$release\SDK\Headers"
Folder "$release\SDK\Libraries"
Folder "$release\SDK\Documentation"
Copy-Item "$repo\engine\*.h" "$release\SDK\Headers" -Force
Copy-Item "$Build\libengine.a","$Build\liblua54.a","$Build\box\bin\libbox2d.a" "$release\SDK\Libraries" -Force
Copy-Item "$repo\docs\NativeNodes.md" "$release\SDK\Documentation" -Force
Tree "$repo\sdk" "$release\SDK\Examples"
Tree "$Build\_deps\box-src\include\box2d" "$release\SDK\Headers\box2d"
Folder "$release\Documentation\Visual Flow"
Copy-Item "$repo\docs\NativeNodes.md" "$release\Documentation\Visual Flow" -Force
Copy-Item "$Build\Nodes.md" "$release\Documentation\Visual Flow" -Force
Tree "$repo\tests" "$release\Tests\Automated Tests"
Copy-Item "$Build\Testing\Temporary\LastTest.log" "$release\Tests" -Force
foreach($image in @("scene","flow","game","code")){
    Copy-Item "$Build\$image.png" "$release\Tests" -Force
}
foreach($item in @("desktop","engine","player","tests","tools","templates","docs","sdk")){
    Tree "$repo\$item" "$source\$item"
}
Copy-Item "$repo\*.md","$repo\build.ps1","$repo\CMakeLists.txt","$repo\.clang-format","$repo\.gitignore" $source -Force
Copy-Item "$repo\*.md" $release -Force
Folder "$release\Tools\Build System"
Copy-Item "$repo\build.ps1","$repo\tools\package.ps1","$repo\tools\dot.iss" "$release\Tools\Build System" -Force
Folder "$release\Tools\Asset Tools"
Copy-Item "$repo\tools\art.py" "$release\Tools\Asset Tools" -Force
& $Compiler /Qp "$PSScriptRoot\dot.iss"
if($LASTEXITCODE){throw "Inno Setup failed"}
Get-ChildItem "$release\Installer","$apps" -Filter "*.exe" | Select FullName,Length | Format-List
