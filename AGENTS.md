# TypeGame Agent Guide

This repository is a Qt/C++ training project for a typing game named TypeGame.
Future coding agents should read these root documents before changing code:

1. `PROJECT_BRIEF.md` - distilled product requirements.
2. `LLM_RULES.md` - operating rules for LLM-assisted development.
3. `ARCHITECTURE.md` - target module layout and design boundaries.
4. `STYLE_GUIDE.md` - C++/Qt style rules distilled from project references.
5. `ACCEPTANCE_CRITERIA.md` - static and dynamic acceptance checks.
6. `TASKS.md` - current implementation roadmap.
7. `ASSETS_MANIFEST.md` - resource paths and usage notes.

Original reference material lives in `.Reference-docs/`. Treat it as source
material and do not edit it unless explicitly asked. Game assets live in
`.Resources/`.

## Agent Operating Rules

- Build one Qt/C++ project that produces `typegame.exe`.
- Implement both games in the same project: Apple and Space.
- Target Qt is Qt5 from the WPS-provided third-party installation, not the
  machine default Qt6. Local expected root:
  `C:\Users\Administrator\Documents\AllPrograms2\WPS\thirdparty_install`.
- The Windows build path targets VS2019 and should work from "x64_x86 Cross
  Tools Command Prompt for VS 2019" through `build_win.bat`.
- Keep game logic testable outside the UI. UI code must not own core rules.
- Prefer Qt APIs for portability. Isolate unavoidable platform-specific code.
- Do not block the UI thread with audio, file I/O, network, or LLM calls.
- Use deterministic inputs in command-line test mode.
- Keep resource loading centralized and never hard-code absolute paths.
- Preserve the project-specific style rules even when generic C++ advice differs.
- Update `TASKS.md` and acceptance notes when a feature meaningfully changes.

## Source Precedence

When documents disagree, follow this order:

1. `.Reference-docs/PROJECT_BRIEF.md` and `.Reference-docs/Testcases.md`
2. `ACCEPTANCE_CRITERIA.md`
3. `STYLE_GUIDE.md` and `.Reference-docs/Kingsoft_Rules.md`
4. Google C++ style guide files under `.Reference-docs/google-cpp-styleguide/`
5. Suggestions in `Brother_Seven_Hints.md`
