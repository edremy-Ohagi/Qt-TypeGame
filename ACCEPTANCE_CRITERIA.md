# Acceptance Criteria

This file converts the reference requirements into checkable delivery criteria.

## Static Acceptance

- Project builds into `typegame.exe`.
- One-click Windows build script exists as `build_win.bat`.
- `build_win.bat` works from "x64_x86 Cross Tools Command Prompt for VS 2019".
- The project targets Qt5 from the WPS third-party installation, not the local
  default Qt6.
- Generated files are not committed:
  - `build*/`
  - `Debug*/`
  - `Release*/`
  - `.sln`
  - `.vcxproj`
- No unused C++ or resource files are left outside the build/resource manifest.
- All bundled images and sounds are registered in `resources/typegame.qrc` and
  loaded through Qt resource aliases, not absolute paths.
- User-facing Chinese text is managed through Qt `.ts/.qm` translation files;
  C++ source uses `tr()` or equivalent extraction-friendly APIs.
- All C++ file names are lowercase.
- Member variables use `m_`.
- Single-argument constructors that are not intentional conversions use
  `explicit`.
- Overridden virtual functions use `override`.
- Non-copyable classes explicitly use `= delete`.
- Header files include the required project-style file comment.
- Code follows `STYLE_GUIDE.md`.

## Dynamic Acceptance

- Main window appears within 3 seconds in functional tests.
- Cold start target is under 200 ms where practical and measured consistently.
- Game does not crash or freeze during normal play, pause/resume, settings
  changes, missing optional resources, or invalid test config.
- CPU and memory usage remain reasonable for a lightweight Qt game.
- Backgrounds scale without obvious blur, stretch, or broken layout.
- Required resolution/DPI checks include:
  - 1366x768
  - 1920x1080
  - 2560x1440
  - 3840x2160
  - 100%, 125%, 150%, 175%, and 200% scaling where available.

## Command-Line Test Acceptance

Command:

```text
typegame.exe <game_name> --test --input <config_file> --output <result_file>
```

Expected behavior:

- `game_name` accepts `apple` and `space`.
- Input JSON is validated before simulation.
- Test mode runs without manual interaction.
- Console output reports loaded settings and progress.
- Output JSON contains at least:
  - game name
  - test duration
  - settings used
  - input sequence summary
  - success/failure counts
  - score or accuracy
  - pass/fail status
  - error list
- Invalid input produces a clear error and non-success exit code.
- Space reward tests use local deterministic words, not the network.

## Apple Acceptance

- Apples spawn above the visible screen at valid random X positions.
- Visible apple letters are unique.
- Falling is smooth and level-dependent.
- Correct key removes the matching apple and increments success.
- Incorrect key does not remove the apple.
- Reaching the failure threshold removes the apple and increments failure.
- The Apple failure threshold is 70% of the current window height.
- Maximum visible apples setting is enforced from 1 to 5.
- Target success count triggers pass/next-level behavior.
- Pause stops movement, spawning, timer, and music.
- Resume continues from the paused state.
- Accuracy calculation is correct.
- Sound setting is respected.
- Missing apple resources do not crash the app.
- Window resize keeps elements in valid positions.

## Space Acceptance

- Enemies spawn above the visible screen at valid random X positions.
- Visible enemy letters are unique.
- Enemy movement follows implemented trajectory strategies smoothly.
- Enemy aircraft move diagonally; meteor-style enemies move slowly downward.
- Correct key launches a bullet toward the matching target.
- Bullet tracking is smooth and resolves hit/miss safely.
- Bullet direction changes gradually with turning acceleration rather than
  snapping directly toward the enemy every frame.
- Destroyed enemy plays explosion and increases score.
- Correct input adds score, wrong input applies a penalty, and higher difficulty
  gives higher correct-hit rewards.
- Enemy landing or collision with player reduces life.
- Life starts at 18 and reaching 0 ends the game.
- Ship moves horizontally and respects bounds.
- Difficulty upgrade interval changes speed and/or enemy count.
- Settings for enemy count, speed, upgrade interval, and reward mode take effect.
- Reward mode generates words every 10 seconds when enabled.
- Reward mode uses SiliconFlow chat completions with model
  `deepseek-ai/DeepSeek-R1-0528-Qwen3-8B` when online.
- Reward words are short, alphabetic, validated, and suitable for typing during
  gameplay.
- LLM failure falls back to local words without interrupting play.
- Completing the reward word restores life to 18.

## Test Coverage

- Non-UI unit test coverage target is more than 80%.
- Unit tests use Qt Test by default.
- Coverage reports use OpenCppCoverage on Windows/MSVC when available.
- Required non-UI test areas:
  - state transitions
  - settings validation
  - letter uniqueness
  - spawn bounds
  - Apple scoring and accuracy
  - Apple failure threshold
  - Space movement/collision/life
  - reward word validation and fallback
  - command-line config parsing and result writing
