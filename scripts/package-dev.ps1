param(
    [string]$PackageName = "TraceNest-dev"
)

$ErrorActionPreference = "Stop"
. "$PSScriptRoot\common.ps1"

$root = Get-TraceNestRoot

& "$PSScriptRoot\create-dev-cert.ps1"
& "$PSScriptRoot\build.ps1" -Configuration Debug

$packageRoot = Join-Path $root "dist\$PackageName"
$exeSource = Join-Path $root "out\install\windows-x64-debug\TraceNest.exe"

if (!(Test-Path $exeSource)) {
    throw "Debug executable was not produced: $exeSource"
}

if (Test-Path $packageRoot) {
    Remove-Item -LiteralPath $packageRoot -Recurse -Force
}

New-Item -ItemType Directory -Path $packageRoot | Out-Null
Copy-Item -LiteralPath $exeSource -Destination $packageRoot

$exe = Join-Path $packageRoot "TraceNest.exe"
& "$PSScriptRoot\sign-dev.ps1" -Path $exe

Write-Host "Development package created and locally signed: $packageRoot"
