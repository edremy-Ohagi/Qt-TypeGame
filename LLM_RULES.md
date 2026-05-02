# LLM Rules

This file defines how future LLM sessions should work on this project.

## First Context To Load

For any non-trivial task, load these files before editing code:

- `AGENTS.md`
- `PROJECT_BRIEF.md`
- `ARCHITECTURE.md`
- `STYLE_GUIDE.md`
- `ACCEPTANCE_CRITERIA.md`
- `TASKS.md`
- `ASSETS_MANIFEST.md`

Only open the original `.Reference-docs/` files when a requirement is unclear or
when verifying exact wording.

## Requirement Discipline

- Finish P0 behavior before adding polish or optional features.
- Do not invent gameplay rules that conflict with the reference brief.
- When the written requirement leaves gameplay numbers unspecified, choose
  simple testable defaults, keep them in config/settings, and document them.
- If online reference behavior is poor, prefer robust behavior and document the
  decision.
- Keep both games inside one project and one executable.
- Every feature must have a deterministic test path, even if its UI is manual.

## Coding Discipline

- Use Qt signals/slots to cross UI, worker, and timer boundaries.
- UI thread owns widgets; worker threads never mutate widgets directly.
- Use value objects for game state where possible.
- Put random generation behind injectable interfaces so test mode can provide
  fixed sequences.
- Put time behind a clock/timer abstraction when it affects tests.
- Do not hard-code absolute paths. Resolve assets through a central resource
  service.
- Register images and sounds in `resources/typegame.qrc`; runtime code should
  load them by qrc aliases through the resource service.
- Do not hard-code Chinese UI strings in C++ source. Use Qt translation APIs
  such as `tr()` or `QT_TR_NOOP`, store Chinese text in `.ts` files, and compile
  `.qm` files as part of the build.
- Do not commit build output, generated Visual Studio files, or unused resource
  files.
- Target Qt5 from the WPS third-party installation, not the machine default Qt6.
- Keep `build_win.bat` compatible with VS2019 "x64_x86 Cross Tools Command
  Prompt for VS 2019".

## AI Feature Rules

Space reward mode uses SiliconFlow when online, but gameplay must never depend
on network success.

- API endpoint: `https://api.siliconflow.cn/v1/chat/completions`.
- Official docs entry: `https://docs.siliconflow.cn/llms.txt`.
- API style: OpenAI-compatible chat completions.
- Model: `deepseek-ai/DeepSeek-R1-0528-Qwen3-8B`.
- LLM calls must be asynchronous.
- Set a timeout.
- Validate returned words: alphabetic, deduplicated, length-bounded, and
  suitable for typing.
- Start with maximum reward word length around 8 characters unless playtesting
  shows it is too easy or too hard.
- Deduplicate active reward words.
- On failure, use a local fallback word list and keep the game running.
- In command-line test mode, disable network calls and use deterministic local
  words.
- Do not hard-code the API key into C++ source. The key may be supplied in a
  delivery config file if the final submission must run without external setup.
  Keep sample files placeholder-based.
- Do not print the full API key in logs, test output, README examples, or error
  messages.

## Design Pattern Rules

Use design patterns only when they reduce real complexity:

- MVC: required for game logic, control, and Qt view separation.
- Factory: good for selecting game modules and creating entities/assets by type.
- Strategy: good for enemy movement, difficulty scaling, and word providers.
- State pattern or explicit state machine: good for game lifecycle transitions.
- Singleton: acceptable only for stateless or process-wide services such as a
  read-only resource registry or logger; avoid global mutable game state.

Every pattern used should be mentioned in the final README/technical document.

## Test Mode Rules

Command-line test mode must:

- Read settings and deterministic input sequences from JSON.
- Run without manual keyboard/mouse interaction.
- Print useful progress to the console.
- Write a JSON result file with counts, duration, pass/fail status, and errors.
- Avoid GUI-only assumptions so it can run in CI or local automation.

## LLM Session Loop

For a feature task:

1. Read the relevant docs and current code.
2. Identify the smallest module boundary that owns the change.
3. Implement the behavior.
4. Add or update tests for non-UI logic.
5. Run the narrowest useful verification.
6. Update `TASKS.md` when task status changes.
7. Summarize what changed and what remains risky.

## Review Checklist For Generated Code

- Can I explain every class and important function in an interview?
- Is UI code separated from rules and state?
- Is the behavior deterministic under test mode?
- Are resources loaded through qrc aliases and the resource service?
- Are user-facing strings translated through Qt `.ts/.qm` files?
- Are thread boundaries explicit?
- Are errors handled without crashing the game?
- Does the code follow `STYLE_GUIDE.md`?
