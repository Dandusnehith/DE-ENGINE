param([string]$Build="$env:TEMP\opencode\dot-build", [string]$Qt="C:\Qt", [string]$Target="all")
$ErrorActionPreference="Stop"
$env:PATH="$Qt\Tools\mingw1510_64\bin;$Qt\Tools\Ninja;$Qt\6.12.1\mingw_64\bin;$env:PATH"
cmake -S $PSScriptRoot -B $Build -G Ninja "-DCMAKE_PREFIX_PATH=$Qt/6.12.1/mingw_64" -DCMAKE_BUILD_TYPE=Release
if ($LASTEXITCODE) {exit $LASTEXITCODE}
cmake --build $Build --parallel 10 --target $Target
if ($LASTEXITCODE) {exit $LASTEXITCODE}
if ($Target -eq "all") {
    ctest --test-dir $Build --output-on-failure
    exit $LASTEXITCODE
}
