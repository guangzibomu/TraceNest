param(
    [ValidateSet("Debug", "Release")]
    [string]$Configuration = "Debug"
)

$ErrorActionPreference = "Stop"
. "$PSScriptRoot\common.ps1"

$root = Get-TraceNestRoot
& "$PSScriptRoot\build.ps1" -Configuration $Configuration

$preset = if ($Configuration -eq "Debug") { "windows-x64-debug" } else { "windows-x64-release" }
$exe = Join-Path $root "out\install\$preset\TraceNest.exe"

if (!(Test-Path $exe)) {
    throw "Executable was not produced: $exe"
}

Start-Process -FilePath $exe
