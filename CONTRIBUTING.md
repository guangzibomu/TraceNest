# Contributing

Thanks for your interest in TraceNest.

## Development Setup

Requirements:

- Windows 10 or newer.
- Visual Studio with the `Desktop development with C++` workload.
- CMake available on `PATH` or bundled with Visual Studio.

Build:

```powershell
.\scripts\build.ps1 -Configuration Release
```

Run a development build:

```powershell
.\scripts\run-dev.ps1 -Configuration Debug
```

## Pull Requests

- Keep changes focused.
- Run a Release build before opening a pull request.
- Mention any ETW, privilege, or UAC behavior changes in the pull request description.
- Avoid committing generated folders such as `out`, `dist`, `.vs`, and Visual Studio intermediate output.

## Security-Sensitive Changes

TraceNest runs with administrator privileges. Changes touching ETW session control, process inspection, UAC manifest behavior, or future signing/release scripts should be reviewed carefully.
