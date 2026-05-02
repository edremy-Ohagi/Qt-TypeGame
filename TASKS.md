# Tasks

This task board is optimized for LLM-assisted iteration. Keep it current as the
project evolves.

## P0 Foundation

- [ ] Replace placeholder `CMakeLists.txt` with a real Qt/C++ project.
- [ ] Configure CMake to prefer WPS-provided Qt5 under
  `C:\Users\Administrator\Documents\AllPrograms2\WPS\thirdparty_install`.
- [ ] Add required one-click Windows build script named `build_win.bat`.
- [ ] Verify `build_win.bat` from VS2019 "x64_x86 Cross Tools Command Prompt".
- [ ] Create `typegame.exe` target.
- [ ] Add main launcher window with Apple and Space entry points.
- [ ] Create `resources/typegame.qrc` and register all image/sound assets.
- [ ] Add shared resource service and map semantic resource IDs to qrc aliases.
- [ ] Add Qt translation files under `translations/`, starting with
  `typegame_zh_CN.ts`.
- [ ] Configure the build to compile `.ts` files to `.qm` files.
- [ ] Add shared settings/config JSON parser with validation.
- [ ] Add shared game state abstractions.
- [ ] Add shared command-line test mode parser.
- [ ] Add logging suitable for debugging and test output.

## P0 Apple

- [ ] Implement Apple model with active apples, unique letters, stats, and level.
- [ ] Implement Apple controller for spawn, fall, input matching, pause, and end.
- [ ] Implement Apple failure threshold at 70% of current window height.
- [ ] Implement Apple view with background, apples, letters, settings, and result UI.
- [ ] Implement Apple settings: speed, count, target, sound.
- [ ] Implement Apple deterministic command-line test runner.
- [ ] Add unit tests for letter allocation, scoring, failure threshold, and state transitions.

## P0 Space

- [ ] Implement Space model with enemies, bullets, ship, score, life, and state.
- [ ] Implement enemy spawn with unique letters and valid X positions.
- [ ] Implement diagonal movement for enemy aircraft.
- [ ] Implement slow vertical movement for meteor-style enemies.
- [ ] Implement keyboard matching and guided bullet tracking with turning acceleration.
- [ ] Implement scoring constants: correct input reward, wrong input penalty,
  higher-difficulty reward multiplier.
- [ ] Implement collision, life deduction, explosion, and score update.
- [ ] Implement Space settings: enemy count, speed level, upgrade interval, reward mode.
- [ ] Implement deterministic Space command-line test runner.
- [ ] Add unit tests for movement, matching, life, score, and state transitions.

## P1 AI Reward Mode

- [ ] Define `WordProvider` interface.
- [ ] Add local fallback word provider.
- [ ] Add SiliconFlow async LLM word provider using chat completions endpoint and
  model `deepseek-ai/DeepSeek-R1-0528-Qwen3-8B`.
- [ ] Add LLM config loading with provider, endpoint, model, timeout, API key,
  and max word length.
- [ ] Validate reward words as short alphabetic words before use.
- [ ] Add reward word display and horizontal movement.
- [ ] Restore life to 18 after full reward word input.
- [ ] Ensure test mode never depends on network.

## P1 Quality

- [ ] Add unit test framework and coverage reporting.
- [ ] Use Qt Test as the default unit test framework.
- [ ] Add OpenCppCoverage-based coverage script or documented local command.
- [ ] Reach more than 80% coverage for non-UI logic.
- [ ] Add command-line sample configs and expected outputs.
- [ ] Run static analysis/cppcheck and fix actionable warnings.
- [ ] Validate startup and resource loading performance.
- [ ] Validate DPI/resolution behavior for required mainstream sizes.

## P2 Documentation And Interview Prep

- [ ] Expand root README with build, run, test, architecture, and design patterns.
- [ ] Fill `TECHNICAL_DOC_TEMPLATE.md` with final implementation details.
- [ ] Add screenshots or GIFs after UI is implemented.
- [ ] Prepare project explanation notes for architecture, debugging, and design patterns.

## Done Definition For Any Feature

- [ ] Requirement is traceable to `PROJECT_BRIEF.md` or a documented task.
- [ ] Logic is outside the view when practical.
- [ ] Test path exists for non-UI behavior.
- [ ] New assets are registered in `.qrc` and referenced through the resource service.
- [ ] New user-facing text is translatable through Qt `.ts/.qm` files.
- [ ] Errors degrade safely.
- [ ] Code follows `STYLE_GUIDE.md`.
- [ ] Relevant task/documentation is updated.
