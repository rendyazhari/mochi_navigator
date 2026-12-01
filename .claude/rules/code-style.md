---
paths:
  - "code/**"
---

# Firmware code style (`code/`)

Rules taken from how the existing code is written. Match them.

- **Files:** flat in `code/`, `snake_case` names. A module is a `.h` + `.cpp` pair (`display_weather.cpp/h`); the sketch entry is `code.ino`. Pure data headers (`nav_icons.h`, `dasai_frames.h`) have no `.cpp`.
- **File header:** every file starts with a `/* ... */` block: module name and one line of purpose.
- **Headers:** include guard `#ifndef NAME_H` / `#define NAME_H` / `#endif // NAME_H`. Declare only the public surface: `extern` globals, then function prototypes under `// Function declarations`.
- **Formatting:** 2-space indent, no tabs, braces on the same line, always braces for `if`/`else` bodies.
- **Naming:** functions and variables `camelCase` (`updateDisplay`, `lastModeSwitch`); types and enum values `PascalCase` / `UPPER_SNAKE` (`DisplayMode`, `MODE_TIME`); macros `UPPER_SNAKE`. Verb-first function names; `init*` for setup, `display*` for a face, `has*`/`is*` for booleans.
- **Scope:** file-local helpers and state are `static`. Shared globals (`display`, `chronos`, `rtc`) are defined once in `code.ino` and declared `extern` where used; do not define new shared globals without a reason.
- **Constants:** tunables and pins go in `config.h` as `#define` (timings in ms, `ENABLE_*` flags 0/1, tone values). No magic numbers in `.cpp` files. Flags are tested with plain `if (ENABLE_X)` so both branches always compile; use `#if` only for compile-time guards (`#error`).
- **Comments:** explain why, not what. Keep existing comments when editing a line. A deliberate shortcut gets a one-line `shortcut: <limit>, <when to upgrade>` comment.
- **Includes:** own header first, then project headers, then system headers.
