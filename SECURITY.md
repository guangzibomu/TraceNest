# Security Policy

TraceNest is an ETW-based Windows monitoring tool and requests administrator elevation.

## Supported Versions

The project is currently an early prototype. Security fixes should target the latest `main` branch.

## Reporting a Vulnerability

Please do not publish exploit details publicly before maintainers have had a chance to review.

Open a private report through GitHub Security Advisories when available, or contact the maintainer privately.

## Security Expectations

- Do not bypass Windows security controls.
- Do not disable Smart App Control, SmartScreen, Defender, or UAC from the application.
- Do not silently start or stop ETW sessions owned by other tools.
- Do not collect or transmit file activity data without explicit user action and documentation.
