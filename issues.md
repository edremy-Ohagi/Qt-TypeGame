# Issues

## Deferred: GUI target uses console subsystem

- Severity: P2
- Status: Deferred by request
- Source: code review finding for `CMakeLists.txt`

`typegame` is currently built as a console-subsystem executable so that
`typegame.exe apple --test --input <json> --output <json>` can be waited on by
PowerShell and can reliably return stdout and exit codes. Normal GUI startup
calls `FreeConsole()` before constructing `QApplication`, but a console window
may still flash when launched from Explorer, and launching normal GUI mode from
a terminal detaches it from the parent console.

Possible follow-up: split the deliverable into a GUI entry point and a CLI test
entry point, or keep a Windows-subsystem GUI target and add a more explicit
test-mode console attach strategy.
