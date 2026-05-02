# Architecture

This is the target architecture for the TypeGame implementation. It is a
starting contract for LLM-assisted development, not a claim that the code
already exists.

## Architectural Style

Use MVC with shared common modules:

- Model: pure or nearly pure C++ game state, rules, entities, scores, settings.
- Controller: timers, input handling, state transitions, spawning, collision,
  command-line test orchestration.
- View: Qt widgets, painting, animations, buttons, dialogs, and DPI-aware layout.

The controller may depend on the model and view interfaces. The model must not
depend on Qt widgets. Prefer keeping model code independent enough to unit test.

## Proposed Directory Layout

```text
src/
  main.cc
  app/
    application.h
    application.cc
    main_window.h
    main_window.cc
    game_factory.h
    game_factory.cc
  common/
    audio/
    config/
    core/
    resources/
    test/
    ui/
  apple/
    apple_model.h
    apple_model.cc
    apple_controller.h
    apple_controller.cc
    apple_view.h
    apple_view.cc
    apple_settings.h
    apple_settings.cc
  space/
    space_model.h
    space_model.cc
    space_controller.h
    space_controller.cc
    space_view.h
    space_view.cc
    space_settings.h
    space_settings.cc
    word_provider.h
    word_provider.cc
tests/
  unit/
  auto_test/
config/
  llm_config.example.json
resources/
  typegame.qrc
translations/
  typegame_zh_CN.ts
scripts/
```

The actual implementation may adjust names, but keep the same responsibility
boundaries.

## Common Modules

### Game Lifecycle

Define an explicit game lifecycle abstraction:

- Apple states: `Idle`, `Playing`, `Paused`, `End`.
- Space states: `Initial`, `Playing`, `Paused`, `End`.

State transitions should be centralized and guarded. Invalid transitions should
fail gracefully and be easy to test.

### Entity Model

Shared entity concepts:

- Stable ID.
- Position and velocity.
- Display letter or text.
- Bounding box for collision and layout.
- Status: active, hit, expired, failed.

Game-specific entities may extend this concept:

- Apple: falling apple, failure threshold.
- Space: enemy, meteor, guided bullet, player ship, reward word.

### Letter Allocation

Use a shared letter allocator that guarantees no duplicate visible letters in a
game scene. It should support deterministic sequences for command-line tests.

### Configuration

Each game has settings objects with validation:

- Apple: level 1-10, max apples 1-5, target success count, sound enabled.
- Space: max enemies 1-10, speed level 1-10, upgrade interval, reward enabled.

Configuration loading should return structured errors instead of crashing.
LLM-related configuration should include provider, endpoint, model name,
timeout, maximum word length, and API key location/value. Source code should not
hard-code the API key.

### Resource Service

Centralize image and sound lookup. Use stable resource IDs instead of scattering
literal file paths through code. Missing resources must produce a placeholder or
safe disabled state rather than a crash.

All image and sound assets should be registered in `resources/typegame.qrc` and
loaded through Qt resource URLs such as `:/apple/images/apple_normal.png`. The
`.Resources/` directory is the source asset library; runtime code should not
load directly from `.Resources/` except in dedicated development tooling. The
resource service owns the mapping from semantic IDs to qrc aliases.

### Localization Service

All user-visible text should use Qt's translation system. Source code should
wrap UI strings with `tr()` or `QT_TR_NOOP`, extract them to `.ts` files under
`translations/`, and compile them to `.qm` files during the build. Chinese UI
text belongs in `.ts` translation files, not scattered through C++ source. Test
fixtures and non-UI protocol values may stay in English constants when they are
not user-facing.

### Audio Service

Audio should be asynchronous or Qt-managed so playback does not block gameplay.
Pause/resume should follow game state. Sound settings must be respected.

### Test Runner

Create command-line runners for `apple` and `space`. They should share:

- JSON input parsing.
- Deterministic random/input streams.
- Console progress output.
- JSON result writing.
- Exit codes for pass/fail.

## Apple Module

Suggested responsibilities:

- `AppleModel`: active apples, score stats, level, target count.
- `AppleController`: spawn timer, fall updates, keyboard matching, pause/end.
- `AppleView`: background, apples, letters, buttons, settings and result dialogs.
- `AppleSettings`: validated settings and defaults.

Important rules:

- Visible apple letters are unique.
- Failure line is exactly 70% of the current window height.
- Accuracy uses success and failure counts only.
- Pausing stops movement, spawning, game timer, and background music.

## Space Module

Suggested responsibilities:

- `SpaceModel`: enemies, bullets, player ship, reward word, score, life.
- `SpaceController`: spawning, movement strategies, keyboard matching, bullets,
  collision, difficulty upgrades, reward mode.
- `SpaceView`: space background, enemies, bullets, player ship, life/score/time,
  menus, settings.
- `WordProvider`: async LLM provider and local fallback provider behind one
  interface.

Important rules:

- Visible enemy letters are unique.
- Enemy aircraft movement is primarily diagonal.
- Meteor-style enemy movement is slower and mostly vertical from top to bottom.
- Bullets target the matched enemy.
- Bullet guidance uses a turning-acceleration model: the bullet's velocity
  direction gradually approaches the target direction instead of snapping to it.
- Enemy hit flow is bullet impact -> explosion animation -> score update.
- Life starts at 18 and restores to 18 after typing a full reward word.
- Reward mode must keep working without network.

### Space Scoring And Difficulty

Exact scoring values are implementation-defined, but the rules must stay
consistent and testable:

- Correct input adds score.
- Wrong input subtracts score or applies a clear penalty.
- Higher difficulty gives higher reward for correct hits.
- Difficulty upgrades may increase enemy speed, increase visible enemy count,
  shorten spawn intervals, or combine these effects.
- All scoring and upgrade constants should live in settings/config, not inside
  view code.

### Word Provider

Use a `WordProvider` interface with at least two implementations:

- `SiliconFlowWordProvider`: calls the OpenAI-compatible chat completions API at
  `https://api.siliconflow.cn/v1/chat/completions` with model
  `deepseek-ai/DeepSeek-R1-0528-Qwen3-8B`.
- Official SiliconFlow LLM docs entry:
  `https://docs.siliconflow.cn/llms.txt`.
- `LocalWordProvider`: deterministic fallback used when the API fails and always
  used in command-line test mode.

Reward words may come from any domain, but they must be short enough for typing
during gameplay. Start with a conservative maximum length such as 8 characters,
then tune after playtesting.

## Threading And Timers

- Use `QTimer` for game ticks where practical.
- Use worker threads or async jobs for LLM/network calls only.
- Communicate worker results back through queued Qt signals.
- Never update QWidget instances from a worker thread.

## Build And Tooling

- Use CMake as the source of truth.
- Target Qt5 from the WPS third-party installation. The local expected root is
  `C:\Users\Administrator\Documents\AllPrograms2\WPS\thirdparty_install`.
- Do not accidentally bind the project to the local default Qt6.
- Target Visual Studio 2019 and verify `build_win.bat` from "x64_x86 Cross
  Tools Command Prompt for VS 2019".
- Keep generated build output under ignored `build*/` directories.
- Do not commit `.sln`, `.vcxproj`, `Debug*/`, or `Release*/`.
- Provide the required one-click Windows build script as `build_win.bat`.

## Test And Coverage Tooling

- Use Qt Test for unit tests.
- Register tests with CTest when practical so CI/local scripts can run them
  consistently.
- Use OpenCppCoverage for Windows/MSVC coverage reports when available.
- Keep non-UI model/controller tests independent from Qt widgets.
