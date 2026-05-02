# Style Guide

This file distills the project-specific C++ style rules for LLM development.
Original sources: `.Reference-docs/Kingsoft_Rules.md` and
`.Reference-docs/google-cpp-styleguide/`.

## Style Precedence

When Google and Kingsoft rules disagree, prefer the project acceptance and
Kingsoft rules. The evaluator explicitly checks several Kingsoft-style items.

## Naming

- File names: all lowercase. Prefer clear words with `_` when needed.
- Class names: PascalCase with complete English words.
- Namespaces: short lowercase English words, for example `typegame`.
- Member variables: prefix with `m_`, for example `m_currentLevel`.
- Static member variables: prefix with `s_`.
- Global variables: avoid them. If unavoidable, prefix with `g_`; file-static
  globals use `gs_`.
- Member functions: lower camel case, for example `startGame()`.
- Free functions: upper camel case, for example `LoadConfig()`.
- Macros: uppercase with underscores, and avoid macros when `constexpr`, `enum`,
  or inline functions are enough.
- Do not use `My` or personal names as class or module prefixes.
- Single-letter variables are allowed only for simple loop indices or
  coordinates such as `x`, `y`, and `z`.

## Header Files

- Every header must be self-contained.
- Prefer including required headers over relying on indirect includes.
- Use include guards in the project-required form:

```cpp
#ifndef __TYPEGAME_FILE_NAME_H__
#define __TYPEGAME_FILE_NAME_H__

// ...

#endif // __TYPEGAME_FILE_NAME_H__
```

- Include order in `.cc` files:
  1. Precompiled header if the project adds one.
  2. Matching header.
  3. System headers.
  4. Third-party headers.
  5. Project headers.
- Keep groups separated by one blank line.

## Required File Header

Every C++ header should start with this project-style comment:

```cpp
/* -------------------------------------------------------------------------
//    文件名      ：    apple_controller.h
//    创建者      ：    your_name
//    创建时间    ：    2026-05-01
//    功能描述    ：    Apple game controller
//    版权信息    ：    Copyright (c) 2026
// -------------------------------------------------------------------------*/
```

Use the actual file name and a precise English function description.

## Class Design

- Initialize every member variable.
- Keep complex initialization out of constructors; use `init()` or factory
  functions when initialization can fail.
- Mark single-argument constructors as `explicit`.
- If a class should not be copied, use `= delete`.
- Mark overridden virtual functions with `override`.
- If a class has virtual functions, give it a virtual destructor.
- Prefer composition over implementation inheritance.
- Use `struct` only for passive data objects with public members.
- Keep data members private unless the type is a passive struct.
- Declaration order: `public`, `protected`, `private`.

## Formatting

- Indentation: tabs for C++ files, tab width 4.
- Braces: Allman style; opening braces on their own line.
- Recommended line length: 120 characters.
- Do not add repeated blank lines.
- Use one blank line between meaningful groups.
- Pointer declaration style: `Type *pValue`.
- Binary operators have spaces around them.
- `if`, `while`, and `for` have one space before `(`.
- If one branch of an `if/else` uses braces, all branches use braces.
- Preprocessor directives start at column 1.
- Namespace contents are not additionally indented.

## Memory And Ownership

- Prefer stack objects and RAII.
- Use `std::unique_ptr` for single-owner heap objects.
- Use `std::vector`, `QVector`, `QString`, and other containers instead of raw
  dynamic arrays.
- Do not use `malloc/free`.
- Do not use `new[]` or `delete[]`.
- Let Qt parent-child ownership manage widgets when appropriate.
- Avoid returning mutable references or pointers to internal members.

## Error Handling

- Avoid exceptions unless a third-party API requires them.
- Prefer explicit status/result objects or Qt-friendly error reporting.
- Resource load failure must not crash gameplay.
- Network/LLM failure must degrade to local fallback behavior.

## Cross-Platform And Qt

- Prefer Qt APIs for filesystem, paths, timers, audio, threading, and UI.
- Manage bundled images and sounds with Qt `.qrc` files. Source code should
  request resources through semantic IDs or qrc aliases, not direct filesystem
  paths into `.Resources/`.
- Manage user-facing text with Qt Linguist `.ts` files and compiled `.qm`
  translation files.
- Do not hard-code path separators; use Qt path helpers.
- Avoid Windows-only APIs. If unavoidable, isolate them behind platform macros.
- Consider DPI scaling when setting sizes, positions, and background rendering.
- Do not block the UI thread.

## Source Text

- Do not hard-code Chinese UI strings in C++ source files. Use `tr()` or
  `QT_TR_NOOP` in code and keep the Chinese translations in `.ts` files.
- Comments should be concise and usually in English, except the required file
  header fields.
- Add comments only for non-obvious logic, intentional rule exceptions, complex
  algorithms, or important TODOs.
