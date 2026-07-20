param(
    [switch]$SkipSigning
)

$ErrorActionPreference = "Stop"
. "$PSScriptRoot\common.ps1"

$root = Get-TraceNestRoot
& "$PSScriptRoot\build.ps1" -Configuration Debug

$exe = Join-Path $root "out\install\windows-x64-debug\TraceNest.exe"

if (!(Test-Path $exe)) {
    throw "Executable was not produced: $exe"
}

if (!$SkipSigning) {
    & "$PSScriptRoot\create-dev-cert.ps1"
    & "$PSScriptRoot\sign-dev.ps1" -Path $exe
}

Start-Process -FilePath $exe
