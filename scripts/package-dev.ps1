param(
    [string]$PackageName = "TraceNest"
)

$ErrorActionPreference = "Stop"
. "$PSScriptRoot\common.ps1"

$root = Get-TraceNestRoot

& "$PSScriptRoot\create-dev-cert.ps1"
& "$PSScriptRoot\package.ps1" -PackageName $PackageName

$exe = Join-Path $root "dist\$PackageName\TraceNest.exe"
& "$PSScriptRoot\sign-dev.ps1" -Path $exe

Write-Host "Development package created and locally signed: $(Split-Path $exe)"
