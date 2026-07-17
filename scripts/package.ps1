param(
    [string]$PackageName = "TraceNest"
)

$ErrorActionPreference = "Stop"
. "$PSScriptRoot\common.ps1"

$root = Get-TraceNestRoot
& "$PSScriptRoot\build.ps1" -Configuration Release

$packageRoot = Join-Path $root "dist\$PackageName"
$exeSource = Join-Path $root "out\install\windows-x64-release\TraceNest.exe"

if (!(Test-Path $exeSource)) {
    throw "Release executable was not produced: $exeSource"
}

if (Test-Path $packageRoot) {
    Remove-Item -LiteralPath $packageRoot -Recurse -Force
}

New-Item -ItemType Directory -Path $packageRoot | Out-Null
Copy-Item -LiteralPath $exeSource -Destination $packageRoot

$oldZipPath = Join-Path $root "dist\$PackageName.zip"
if (Test-Path $oldZipPath) {
    Remove-Item -LiteralPath $oldZipPath -Force
}

Write-Host "Package folder created: $packageRoot"
