param(
    [ValidateSet("Debug", "Release")]
    [string]$Configuration = "Release"
)

$ErrorActionPreference = "Stop"
. "$PSScriptRoot\common.ps1"

$root = Get-TraceNestRoot
$cmake = Get-TraceNestCMake
$generator = Get-TraceNestCMakeGenerator -CMake $cmake
$configName = $Configuration.ToLowerInvariant()
$buildDir = Join-Path $root "out\build\windows-x64-$configName"
$installPrefix = Join-Path $root "out\install\windows-x64-$configName"

Push-Location $root
try {
    & $cmake -S $root -B $buildDir -G $generator -A x64 -DCMAKE_INSTALL_PREFIX="$installPrefix" -DTRACENEST_STATIC_RUNTIME=ON
    if ($LASTEXITCODE -ne 0) {
        throw "CMake configure failed with exit code $LASTEXITCODE."
    }

    & $cmake --build $buildDir --config $Configuration
    if ($LASTEXITCODE -ne 0) {
        throw "CMake build failed with exit code $LASTEXITCODE."
    }

    & $cmake --install $buildDir --config $Configuration
    if ($LASTEXITCODE -ne 0) {
        throw "CMake install failed with exit code $LASTEXITCODE."
    }
}
finally {
    Pop-Location
}
