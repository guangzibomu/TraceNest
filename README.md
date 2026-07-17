# TraceNest

TraceNest is a Windows C++ desktop application for ETW-based file activity monitoring.

> Status: early v1.0 prototype. The project is under active development and the ETW parser/classifier is not yet production complete.

## Features

- Native Win32 desktop application.
- ETW-based Windows file activity monitoring.
- Administrator elevation through an embedded UAC manifest.
- Application -> process -> thread tree view.
- English and Chinese UI language switcher.
- Portable Release output folder.

## Project Layout

- `src/ui`: native Win32 desktop shell.
- `src/etw`: realtime ETW session and event consumption.
- `src/core`: in-memory file activity aggregation.
- `src/platform`: Windows process and permission helpers.
- `include/tracenest`: public project headers.
- `scripts/build.ps1`: configure, build, and install the app locally.
- `scripts/run-dev.ps1`: build and launch a development build.
- `scripts/package.ps1`: build Release and create a portable package folder.

## Requirements

- Windows 10 or newer.
- Visual Studio with the `Desktop development with C++` workload.
- CMake, either on `PATH` or bundled with Visual Studio.
- Administrator permission. The executable requests elevation through its embedded UAC manifest.

## Build

```powershell
.\scripts\build.ps1 -Configuration Release
```

The executable is installed to:

```text
out\install\windows-x64-release\TraceNest.exe
```

## Run During Development

```powershell
.\scripts\run-dev.ps1 -Configuration Debug
```

## Create a Portable Package Folder

```powershell
.\scripts\package.ps1
```

The package folder is written to:

```text
dist\TraceNest
```

After copying the folder to another Windows x64 machine, run:

```text
TraceNest.exe
```

Windows should show a UAC prompt before the app starts. Without administrator elevation, ETW kernel file monitoring is disabled.

The project is configured to statically link the MSVC runtime in Release builds, which keeps the portable package simple.

## GitHub Actions

The repository includes a Windows CI workflow at `.github/workflows/windows.yml`.

It builds the Release configuration on `windows-latest` and uploads the packaged executable folder as an artifact.

See `docs/github-setup.md` for publishing this local repository to GitHub.

## Security Note

TraceNest requests administrator elevation because kernel ETW file monitoring requires elevated privileges. Review code changes carefully before running development builds.

## License

This project is licensed under the MIT License. See `LICENSE`.
