$ErrorActionPreference = "Stop"

function Get-TraceNestRoot {
    $scriptPath = $PSScriptRoot
    return (Resolve-Path (Join-Path $scriptPath "..")).Path
}

function Get-TraceNestCMake {
    $fromPath = Get-Command cmake -ErrorAction SilentlyContinue
    if ($fromPath) {
        return $fromPath.Source
    }

    $vsCMake = Join-Path $env:ProgramFiles "Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
    if (Test-Path $vsCMake) {
        return $vsCMake
    }

    $candidates = Get-ChildItem -Path (Join-Path $env:ProgramFiles "Microsoft Visual Studio") -Recurse -Filter cmake.exe -ErrorAction SilentlyContinue |
        Where-Object { $_.FullName -like "*CommonExtensions*Microsoft*CMake*" } |
        Select-Object -First 1

    if ($candidates) {
        return $candidates.FullName
    }

    throw "CMake was not found. Install Visual Studio with the Desktop development with C++ workload, or install CMake and add it to PATH."
}

function Get-TraceNestCMakeGenerator {
    param(
        [Parameter(Mandatory = $true)]
        [string]$CMake
    )

    $capabilities = (& $CMake -E capabilities) | ConvertFrom-Json
    $generators = @($capabilities.generators | Where-Object { $_.name -like "Visual Studio *" })

    foreach ($preferred in @("Visual Studio 18 2026", "Visual Studio 17 2022")) {
        if ($generators.name -contains $preferred) {
            return $preferred
        }
    }

    if ($generators.Count -gt 0) {
        return $generators[0].name
    }

    throw "No Visual Studio CMake generator was found. Install Visual Studio with the Desktop development with C++ workload."
}
